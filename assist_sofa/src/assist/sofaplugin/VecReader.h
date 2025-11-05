#pragma once
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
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
    Params<int> d_start_line;
    Params<int> d_end_line;

    VecReader()
        : d_signal(initSignal(&d_signal, "tick", "Trigger to read next timestep line")),
          d_output_positions(initDataOut(&d_output_positions, "positions", "Output positions read from file")),
          d_file_path(initParams(&d_file_path, "filePath", "Input file path")),
          d_loop(initParams(&d_loop, true, "loop", "Loop back to start when EOF")),
          d_start_line(initParams(&d_start_line, 1, "startLine", "First line (1-based) in playback window")),
          d_end_line(initParams(&d_end_line, -1, "endLine", "Last line (1-based, -1 = auto last)"))
    {

        installTask("VecReaderInitTask", std::bind(&VecReader::initReader, this, std::placeholders::_1))
            .addInputs(core::TaskInput_OnParamModification::create({ &d_file_path }));

        installTask("VecReaderTask", std::bind(&VecReader::execute, this, std::placeholders::_1))
            // .addRequirements(core::TaskRequirement_Connected::create({&d_file_path}))
            .addInputs(core::TaskInput_OnSignal::create({&d_signal}))
            // .addInputs(core::TaskInput_OnParamModification::create({&d_file_path}));
            ;
    }

    ~VecReader() override { clearCache(); }

    void execute(core::TaskEvent*)
    {
        if (!m_loaded || m_frames.empty())
            return;

        size_t startIdx, endIdx;
        computeRange(startIdx, endIdx);
        if (startIdx >= m_frames.size())
            return;

        if (m_currentIdx < startIdx || m_currentIdx > endIdx)
            m_currentIdx = startIdx;

        d_output_positions.setValue(m_frames[m_currentIdx]);

        advanceRange(startIdx, endIdx);
    }

private:
    std::vector<VecType<T>> m_frames;
    bool   m_loaded = false;
    size_t m_currentIdx = 0;
    std::mutex m_mutex;

    void initReader(core::TaskEvent*)
    {
        const std::string path = d_file_path.getValue().getFullPath();
        clearCache();
        if (path.empty())
            return;

        std::ifstream in(path);
        if (!in.is_open())
        {
            std::cerr << "[VecReader] Cannot open file: " << path << std::endl;
            return;
        }

        std::string line;
        size_t lineNumber = 0;
        while (std::getline(in, line))
        {
            ++lineNumber;
            if (trim(line).empty())
                continue;

            VecType<T> frame;
            if (parseLine(line, frame))
            {
                m_frames.push_back(std::move(frame));
            }
            else
            {
                std::cerr << "[VecReader] Skipping unparsable line " << lineNumber << std::endl;
            }
        }
        in.close();

        m_loaded = true;
        m_currentIdx = 0;

        std::cout << "[VecReader] Loaded " << m_frames.size()
                  << " frames from " << path << std::endl;
    }

    void computeRange(size_t& startIdx, size_t& endIdx)
    {
        if (m_frames.empty())
        {
            startIdx = endIdx = 0;
            return;
        }
        int s = d_start_line.getValue();
        int e = d_end_line.getValue();

        if (s < 1) s = 1;
        if (e < 0 || e > (int)m_frames.size()) e = (int)m_frames.size();
        if (e < 1) e = 1;
        if (s > e) std::swap(s, e);

        startIdx = (size_t)(s - 1);
        endIdx   = (size_t)(e - 1);

        if (startIdx >= m_frames.size()) startIdx = m_frames.size() - 1;
        if (endIdx   >= m_frames.size()) endIdx   = m_frames.size() - 1;
    }

    void advanceRange(size_t startIdx, size_t endIdx)
    {
        if (m_frames.empty()) return;

        if (m_currentIdx >= endIdx)
        {
            if (d_loop.getValue())
                m_currentIdx = startIdx;
            // else stay on last frame
        }
        else
        {
            ++m_currentIdx;
        }
    }

    bool parseLine(const std::string& line, VecType<T>& positions)
    {
        std::istringstream iss(line);
        std::vector<double> values;
        double v;
        while (iss >> v)
            values.push_back(v);

        if (values.empty() || values.size() % 3 != 0)
            return false;

        size_t n = values.size() / 3;
        positions.resize(n);
        for (size_t i = 0; i < n; ++i)
        {
            positions[i][0] = values[3 * i + 0];
            positions[i][1] = values[3 * i + 1];
            positions[i][2] = values[3 * i + 2];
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

    void clearCache()
    {
        m_frames.clear();
        m_loaded = false;
        m_currentIdx = 0;
    }
};

}
