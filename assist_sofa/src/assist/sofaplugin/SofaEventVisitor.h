#pragma once

#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class SofaEventVisitor : public core::TaskNode {
public:
    class TreeGraph {
    public:
        typedef std::shared_ptr<TreeGraph> SPtr;
        std::map<std::string,SPtr> map;
        TreeGraph * parent;
        unsigned ncall;

        SPtr find(const std::string & ev) {
            for (auto it = map.cbegin();it!=map.cend();it++) {
                if (it->first == ev) return it->second;
            }
            return NULL;
        }

        TreeGraph() : parent(NULL), ncall(0) {}
        TreeGraph(TreeGraph * p) : parent(p), ncall(0) {}
    };

    SignalIn<SofaVisitorEvent> d_in;

    SofaEventVisitor()
    : d_in(initSignal(&d_in,"root",""))
    , m_paused_begin_process(NULL)
    , m_paused_end_process(NULL)
    {

        m_current_level = &m_map;

        installTask("processSofaEvent",[this](core::TaskEvent* ev) {
            SofaVisitorEvent * e = ev->as<SofaVisitorEvent>();
            if (e->m_type == SofaVisitorEvent::EVENT_START) processSofaBeginEvent(e->m_action);
            else processSofaEndEvent(e->m_action);
        })
        .addInputs(core::TaskInput_OnSignal::create({&d_in}));
    }

    void processSofaBeginEvent(sofa::simulation::Visitor* v) {
        const std::string & name = v->getClassName();

        if (m_toPause_begin.find(name) != m_toPause_begin.cend()) {
            m_pausing_event = name;
            m_paused_begin_process = core::helper::Scheduler::getCurrentProcess();
            core::helper::Scheduler::pause();
        }

        auto it = m_current_level->find(name);

        if (it != NULL) {
            m_current_level->ncall++;
            m_current_level = it.get();
        } else {
            TreeGraph::SPtr visitor = TreeGraph::SPtr(new TreeGraph(m_current_level));
            m_current_level->map[name] = visitor;
            m_current_level->ncall++;
            m_current_level = visitor.get();
        }
    }

    void processSofaEndEvent(sofa::simulation::Visitor* v) {
        const std::string & name = v->getClassName();

        m_current_level = m_current_level->parent;
        if (m_current_level == NULL) m_current_level = &m_map;

        if (m_toPause_end.find(name) != m_toPause_end.cend()) {
            m_pausing_event = name;
            m_paused_end_process = core::helper::Scheduler::getCurrentProcess();
            core::helper::Scheduler::pause();
        }
    }

    const TreeGraph * getMap() const { return & m_map; }

    void pauseBegin(const std::string & m) { m_toPause_begin.insert(m); }

    void pauseEnd(const std::string & m) { m_toPause_end.insert(m); }

    void clearPauseBegin(const std::string & m) { m_toPause_begin.erase(m); }

    void clearPauseEnd(const std::string & m) { m_toPause_end.erase(m); }

    bool isPauseBegin(const std::string & n) { return m_toPause_begin.find(n) != m_toPause_begin.cend(); }

    bool isPauseEnd(const std::string & n) { return m_toPause_end.find(n) != m_toPause_end.cend(); }

    const void * getPausedBeginProcess() { return m_paused_begin_process; }

    const void * getPausedEndProcess() { return m_paused_end_process; }

    const std::string & getPausedProcessName() { return m_pausing_event; }

    void unpause_begin() {
        if (m_paused_begin_process == NULL) return;

        clearPauseBegin(m_pausing_event);
        m_pausing_event = std::string();

        core::helper::Scheduler::unpause(m_paused_begin_process);
        m_paused_begin_process = NULL;
    }

    void unpause_end() {
        if (m_paused_end_process == NULL) return;

        clearPauseEnd(m_pausing_event);
        m_pausing_event = std::string();

        core::helper::Scheduler::unpause(m_paused_end_process);
        m_paused_end_process = NULL;
    }

protected:
    TreeGraph m_map;
    TreeGraph * m_current_level;
    std::set<std::string> m_toPause_begin;
    std::set<std::string> m_toPause_end;
    const void * m_paused_begin_process;
    const void * m_paused_end_process;
    std::string m_pausing_event;

};

}
