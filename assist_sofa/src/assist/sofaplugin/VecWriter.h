#pragma once
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/type/Vec.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <iostream>

namespace assist::core
{

template <
    typename T,
    template <typename, typename...> class VecType = sofa::type::vector>
class VecWriter : public assist::core::TaskNode
{
public:
    DataLinkIn<VecType<T>> d_input_positions;
    SignalIn<TaskEvent_Any> d_signal;
    Params<std::string> d_file_path;
    Params<bool> d_flush;
    Params<bool> d_signalOnly;

    VecWriter()
        : d_input_positions(initLink(&d_input_positions, "positions", "Link to positions (vector<T>)")),
          d_signal(initSignal(&d_signal, "tick", "Signal to trigger a write step")),
          d_file_path(initParams(&d_file_path, "filePath", "Output file path")),
          d_flush(initParams(&d_flush, true, "flush", "Flush after each write")),
          d_signalOnly(initParams(&d_signalOnly, false, "signalOnly", "If true write only on signal"))
    {
        installTask("VecWriterTask", std::bind(&VecWriter::execute, this, std::placeholders::_1))
            .addRequirements(core::TaskRequirement_Connected::create({&d_input_positions}))
            // .addInputs(core::TaskInput_OnModification::create({&d_input_positions}))
            .addInputs(core::TaskInput_OnSignal::create({&d_signal}))
            .addInputs(core::TaskInput_OnParamModification::create({&d_file_path}));
    }

    ~VecWriter() override { closeFile(); }

    void execute(core::TaskEvent*)
    {
        ensureFileOpen();
        if (!m_out.is_open())
        {
            std::cerr << "[VecWriter] Cannot open file: " << d_file_path.getValue() << std::endl;
            return;
        }
        const auto& positions = d_input_positions.getValue();
        if (positions.empty()) return;

        bool first = true;
        for (const auto& p : positions)
        {
            if (!first) m_out << ' ';
            first = false;
            m_out << (double)p[0] << ' ' << (double)p[1] << ' ' << (double)p[2];
        }
        m_out << '\n';
        if (d_flush.getValue()) m_out.flush();
    }

private:
    std::ofstream m_out;
    std::string m_openedPath;
    std::mutex m_mutex;

    void ensureFileOpen()
    {
        std::scoped_lock lock(m_mutex);
        const std::string& target = d_file_path.getValue();
        if (target.empty()) return;
        if (m_out.is_open() && target == m_openedPath) return;

        closeFile();

        std::filesystem::path p(target);
        if (p.has_parent_path())
        {
            std::error_code ec;
            std::filesystem::create_directories(p.parent_path(), ec);
            if (ec)
                std::cerr << "[VecWriter] Directory create failed: " << ec.message() << std::endl;
        }

        m_out.open(target, std::ios::out | std::ios::app);
        if (m_out.is_open()) m_openedPath = target;
    }

    void closeFile()
    {
        if (m_out.is_open())
        {
            m_out.flush();
            m_out.close();
        }
        m_openedPath.clear();
    }
};

}
