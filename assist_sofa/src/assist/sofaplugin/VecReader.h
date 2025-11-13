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

namespace assist::core {

template <
    typename T,
    template <typename, typename...> class VecType = sofa::type::vector>
class VecReader : public TaskNode {
public:
    core::DataOut<VecType<T>> d_output_positions;
    core::Params<core::Filename> d_file_path;
    core::Params<bool> d_loop;
    core::Params<int> d_start_line;
    core::Params<int> d_end_line;

    // // -----------------------------------------------
    // // Internal Tasks
    // // -----------------------------------------------
    // class Task_Init : public core::LocalTask<VecReader>,
    //                   public core::TaskRequirement<>,
    //                   public core::TaskInput<core::TaskInput_OnParamModification,TaskInput_OnAnySignal,TaskInput_OnTaskValidation> {
    // public:
    //     Task_Init(const core::BaseInitTask &init) : core::LocalTask<VecReader>(init) {}

    //     void on_modification(core::TaskEvent_ParamModification* ) override {
    //         this->owner()->initReader();
    //     }
    // };

    class Task_Read : public core::LocalTask<VecReader>,
                      public core::TaskRequirement<>,
                      public core::TaskInput<core::TaskInput_OnModification,TaskInput_OnAnySignal,TaskInput_OnTaskValidation> {
    public:
        Task_Read(const core::BaseInitTask &init)
        : core::LocalTask<VecReader>(init) {

        }

        void on_any_signal() override {
            this->owner()->execute();
        }

        void on_modification(core::TaskEvent_Modification* ) override {
            this->owner()->initReader();
        }

        void on_validation(core::TaskEvent_TaskValidation *) {
            this->owner()->initReader();
        }
    };

    Task_Read m_taskRead;

    // -----------------------------------------------
    // Constructor
    // -----------------------------------------------
    VecReader()
        : d_output_positions(initDataOut(&d_output_positions, "positions", "Output positions read from file"))
        , d_file_path(initParams(&d_file_path, "filePath", "Input file path"))
        , d_loop(initParams(&d_loop, true, "loop", "Loop back to start when EOF"))
        , d_start_line(initParams(&d_start_line, 1, "startLine", "First line (1-based) in playback window"))
        , d_end_line(initParams(&d_end_line, -1, "endLine", "Last line (1-based, -1 = auto last)"))
        // , m_taskInit(_init("VecReaderInitTask", "Initialize the VecReader from the input file"))
        , m_taskRead(_init("VecReaderTask", "Read next timestep line from file"))
    {
        // m_taskInit.addRequirementsConnected({&d_file_path});
        // m_taskRead.addRequirementsConnected({&d_output_positions});

        // m_taskInit.addInputsParamsModification();
    }

    // -----------------------------------------------
    // Methods
    // -----------------------------------------------
    ~VecReader() override { clearCache(); }

    void execute() {
        if (!m_loaded || m_frames.empty()) return;

        size_t startIdx, endIdx;
        computeRange(startIdx, endIdx);
        if (startIdx >= m_frames.size()) return;

        if (m_currentIdx < startIdx || m_currentIdx > endIdx) m_currentIdx = startIdx;

        d_output_positions.setValue(m_frames[m_currentIdx]);

        advanceRange(startIdx, endIdx);
    }

private:
    std::vector<VecType<T>> m_frames;
    bool m_loaded = false;
    size_t m_currentIdx = 0;
    std::mutex m_mutex;

    void initReader() {
        const std::string path = d_file_path.getValue().getFullPath();
        clearCache();
        if (path.empty()) return;

        std::ifstream in(path);
        if (!in.is_open()) {
            std::cerr << "[VecReader] Cannot open file: " << path << std::endl;
            return;
        }

        std::string line;
        size_t lineNumber = 0;
        while (std::getline(in, line)) {
            ++lineNumber;
            if (trim(line).empty()) continue;

            VecType<T> frame;
            if (parseLine(line, frame)) m_frames.push_back(std::move(frame));
            else std::cerr << "[VecReader] Skipping unparsable line " << lineNumber << std::endl;
        }
        in.close();

        m_loaded = true;
        m_currentIdx = 0;

        std::cout << "[VecReader] Loaded " << m_frames.size()
                  << " frames from " << path << std::endl;
    }

    void computeRange(size_t& startIdx, size_t& endIdx) {
        if (m_frames.empty()) {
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
        if (endIdx >= m_frames.size())   endIdx   = m_frames.size() - 1;
    }

    void advanceRange(size_t startIdx, size_t endIdx) {
        if (m_frames.empty()) return;

        if (m_currentIdx >= endIdx) {
            if (d_loop.getValue()) m_currentIdx = startIdx;
        } else {
            ++m_currentIdx;
        }
    }

    bool parseLine(const std::string& line, VecType<T>& positions) {
        std::istringstream iss(line);
        std::vector<double> values;
        double v;
        while (iss >> v) values.push_back(v);

        if (values.empty() || values.size() % 3 != 0) return false;

        size_t n = values.size() / 3;
        positions.resize(n);
        for (size_t i = 0; i < n; ++i) {
            positions[i][0] = values[3*i + 0];
            positions[i][1] = values[3*i + 1];
            positions[i][2] = values[3*i + 2];
        }
        return true;
    }

    static std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return {};
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    void clearCache() {
        m_frames.clear();
        m_loaded = false;
        m_currentIdx = 0;
    }

public:
    const char * getHelp() const override {
        return R"md(
Reads frames of vector data from a file and outputs them sequentially.

**Inputs**
- `filePath`: Path to the input file.
- `tick`: Signal to read the next frame.
- `loop`: Whether to loop back at the end.
- `startLine`, `endLine`: Playback range.

**Outputs**
- `positions`: Vector of positions for the current frame.
)md";
    }
};

}
