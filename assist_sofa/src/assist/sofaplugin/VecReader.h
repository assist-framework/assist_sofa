#pragma once
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/type/Vec.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <iostream>
#include <assist/core/type/FileName.h>

namespace assist::core
{

template <
    typename T,
    template <typename, typename...> class VecType = sofa::type::vector>
class VecReader : public assist::core::TaskNode
{
public:
    SignalIn<TaskEvent_Any> d_signal;
    DataOut<VecType<T>> d_output_positions;
    Params<core::Filename> d_file_path;
    Params<bool> d_loop;
    Params<bool> d_skip_comments;
    Params<int> d_start_line;
    Params<int> d_end_line;

    VecReader()
        : d_signal(initSignal(&d_signal, "tick", "Trigger to read next timestep line")),
          d_output_positions(initDataOut(&d_output_positions, "positions", "Output positions read from file")),
          d_file_path(initParams(&d_file_path, "filePath", "Input file path")),
          d_loop(initParams(&d_loop, true, "loop", "Loop back to start when EOF")),
          d_skip_comments(initParams(&d_skip_comments, true, "skipComments", "Skip empty or comment lines")),
          d_start_line(initParams(&d_start_line, 1, "startLine", "First line (1-based) in playback window")),
          d_end_line(initParams(&d_end_line, -1, "endLine", "Last line (1-based, -1 = auto last)"))
    {
        installTask("VecReaderTask", std::bind(&VecReader::execute, this, std::placeholders::_1))
            // .addRequirements(core::TaskRequirement_Connected::create({&d_file_path}))
            .addInputs(core::TaskInput_OnSignal::create({&d_signal}))
            .addInputs(core::TaskInput_OnParamModification::create({&d_file_path}));
    }

    ~VecReader() override { closeFile(); }

    void execute(core::TaskEvent*)
    {
        ensureFileOpen();
        if (!m_in.is_open())
        {
            std::cerr << "[VecReader] Cannot open file: " << d_file_path.getValue().getFullPath() << std::endl;
            return;
        }

        ensureIndex();
        if (m_lineOffsets.empty())
            return;

        size_t startIdx, endIdx;
        computeRange(startIdx, endIdx);
        if (startIdx >= m_lineOffsets.size())
            return;

        if (m_currentIdx < startIdx || m_currentIdx > endIdx)
            m_currentIdx = startIdx;

        // we look for the line offset and read
        std::string line;
        if (!readIndexedLine(m_currentIdx, line))
            return;

        VecType<T> positions;
        if (!parseLine(line, positions))
        {
            std::cerr << "[VecReader] Parse error in line index " << m_currentIdx+1 << std::endl;
            advanceRange(startIdx, endIdx);
            return;
        }
        d_output_positions.setValue(std::move(positions));

        // std::cout<<"current line to process: "<<m_currentIdx<<std::endl;

        advanceRange(startIdx, endIdx);
    }

private:
    std::ifstream m_in;
    std::string m_openedPath;
    std::mutex m_mutex;

    // Indexing
    std::vector<std::streampos> m_lineOffsets;
    bool m_indexDirty = true;
    size_t m_currentIdx = 0;

    void ensureFileOpen()
    {
        std::scoped_lock lock(m_mutex);
        const std::string& path = d_file_path.getValue().getFullPath();
        if (path.empty()) return;
        if (m_in.is_open() && path == m_openedPath) return;
        closeFile();
        m_in.open(path);
        if (m_in.is_open())
        {
            m_openedPath = path;
            m_indexDirty = true;
        }
        else
            std::cerr << "[VecReader] Failed to open: " << path << std::endl;
    }

    void ensureIndex()
    {
        if (!m_indexDirty) return;
        m_lineOffsets.clear();
        if (!m_in.is_open()) return;

        m_in.clear();
        m_in.seekg(0, std::ios::beg);
        while (true)
        {
            std::streampos pos = m_in.tellg();
            if (pos == std::streampos(-1)) break;
            std::string line;
            if (!std::getline(m_in, line)) break;

            if (d_skip_comments.getValue())
            {
                std::string t = trim(line);
                if (t.empty() || t.rfind("#", 0) == 0)
                    continue;
            }
            m_lineOffsets.push_back(pos);
        }
        m_in.clear();
        m_indexDirty = false;
        m_currentIdx = 0; // reset
    }

    void computeRange(size_t& startIdx, size_t& endIdx)
    {
        if (m_lineOffsets.empty())
        {
            startIdx = endIdx = 0;
            return;
        }
        int s = d_start_line.getValue();
        int e = d_end_line.getValue();
        if (s < 1) s = 1;
        if (e < 0 || e > (int)m_lineOffsets.size()) e = (int)m_lineOffsets.size();
        if (e < 1) e = 1;
        if (s > e) std::swap(s,e);
        startIdx = (size_t)(s - 1);
        endIdx   = (size_t)(e - 1);
        if (startIdx >= m_lineOffsets.size()) startIdx = m_lineOffsets.size() - 1;
        if (endIdx >= m_lineOffsets.size()) endIdx = m_lineOffsets.size() - 1;
    }

    void advanceRange(size_t startIdx, size_t endIdx)
    {
        if (m_lineOffsets.empty()) return;
        if (m_currentIdx >= endIdx)
        {
            if (d_loop.getValue())
                m_currentIdx = startIdx;
            else if (m_currentIdx < endIdx)
                ++m_currentIdx;
        }
        else
            ++m_currentIdx;
    }

    bool readIndexedLine(size_t idx, std::string& out)
    {
        if (idx >= m_lineOffsets.size()) return false;
        m_in.clear();
        m_in.seekg(m_lineOffsets[idx]);
        return static_cast<bool>(std::getline(m_in, out));
    }

    bool readNextValidLine(std::string&) { return false; }

    bool parseLine(const std::string& line, VecType<T>& positions)
    {
        std::istringstream iss(line);
        std::vector<double> values;
        double v;
        while (iss >> v) values.push_back(v);
        if (values.empty() || values.size() % 3 != 0) return false;
        size_t n = values.size() / 3;
        positions.resize(n);
        for (size_t i = 0; i < n; ++i)
        {
            positions[i][0] = values[3*i+0];
            positions[i][1] = values[3*i+1];
            positions[i][2] = values[3*i+2];
        }
        return true;
    }

    static std::string trim(const std::string& s)
    {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return {};
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    void closeFile()
    {
        if (m_in.is_open()) m_in.close();
        m_openedPath.clear();
        m_indexDirty = true;
        m_lineOffsets.clear();
    }
};

}
