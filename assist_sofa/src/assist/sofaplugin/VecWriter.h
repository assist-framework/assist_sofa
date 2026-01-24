#pragma once
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/type/Vec.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <iostream>

namespace assist::core {

template <
    typename T,
    template <typename, typename...> class VecType = sofa::type::vector>
class VecWriter : public SimpleTaskNode
                , public core::TaskRequirement_Connected
                , public core::TaskInput_OnModification
                , public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<VecType<T>> d_input_positions;
    core::Params<std::string> d_file_path;
    core::Params<bool> d_flush;
    core::Params<bool> d_signalOnly;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    VecWriter()
        : core::TaskInput_OnAnySignal("signal","Signal running the task")
        , d_input_positions(initLink(&d_input_positions, "positions", "Link to positions (vector<T>)"))
        , d_file_path(initParams(&d_file_path, "filePath", "Output file path"))
        , d_flush(initParams(&d_flush, true, "flush", "Flush after each write"))
        , d_signalOnly(initParams(&d_signalOnly, false, "signalOnly", "Write only when triggered by signal"))
    {
        addRequirementsConnected({&d_input_positions});

        addInputModification({&d_file_path});
    }

    void on_modification(core::TaskEvent_Modification* ) override {
        if (!d_signalOnly.getValue()) write();
    }

    void on_any_signal() override {
        if (d_signalOnly.getValue())
            write();
    }

    ~VecWriter() override { closeFile(); }

private:
    std::ofstream m_out;
    std::string m_openedPath;
    std::mutex m_mutex;

    void write() {
        ensureFileOpen();
        if (!m_out.is_open()) {
            std::cerr << "[VecWriter] Cannot open file: " << d_file_path.getValue() << std::endl;
            return;
        }

        const auto& positions = d_input_positions.getValue();
        if (positions.empty()) return;

        bool first = true;
        for (const auto& p : positions) {
            if (!first) m_out << ' ';
            first = false;
            m_out << (double)p[0] << ' ' << (double)p[1] << ' ' << (double)p[2];
        }
        m_out << '\n';
        if (d_flush.getValue()) m_out.flush();
    }

    void ensureFileOpen() {
        std::scoped_lock lock(m_mutex);
        const std::string& target = d_file_path.getValue();
        if (target.empty()) return;
        if (m_out.is_open() && target == m_openedPath) return;

        closeFile();

        std::filesystem::path p(target);
        if (p.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(p.parent_path(), ec);
            if (ec)
                std::cerr << "[VecWriter] Directory creation failed: " << ec.message() << std::endl;
        }

        m_out.open(target, std::ios::out | std::ios::app);
        if (m_out.is_open()) m_openedPath = target;
    }

    void closeFile() {
        if (m_out.is_open()) {
            m_out.flush();
            m_out.close();
        }
        m_openedPath.clear();
    }

};

}
