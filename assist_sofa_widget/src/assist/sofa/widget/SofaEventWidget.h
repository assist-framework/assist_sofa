//#pragma once

//#include <assist/visual/widget/WidgetData.h>
//#include <assist/core/model/nodes/DataNode.h>
//#include <assist/core/model/links/Params.h>
//#include <imgui_internal.h>
//#include <assist/sofaplugin/SofaEventVisitor.h>

//namespace assist::sofaplugin {

//class SofaEventWidget : public assist::visual::TBaseWidget<SofaEventVisitor> {
//public:

//    SofaEventWidget(core::Base::SPtr d)
//    : assist::visual::TBaseWidget<SofaEventVisitor>(d) {}

//    void draw(float , float ) override {
//        SofaEventVisitor * data = this->getThis();
//        if(data == NULL) return;

//        draw_level(data, data->getMap());
//    }

//    void drawPauseBeginCheckBox(SofaEventVisitor * data, const std::string & ev) {
//        bool pause = data->isPauseBegin(ev);
//        if (ImGui::Checkbox("##PAUSE",&pause)) {
//            if (pause) data->pauseBegin(ev);
//            else data->clearPauseBegin(ev);
//        }
//    }

//    void drawBeginPauseResume(SofaEventVisitor * data) {
//        if (ImGui::ArrowButton("##UNPAUSE",ImGuiDir_Right)) {
//            data->unpause_begin();
//        }
//    }

//    void drawPauseEndCheckBox(SofaEventVisitor * data, const std::string & ev) {
//        bool pause = data->isPauseEnd(ev);
//        if (ImGui::Checkbox("##PAUSE",&pause)) {
//            if (pause) data->pauseEnd(ev);
//            else data->clearPauseEnd(ev);
//        }
//    }

//    void drawEndPauseResume(SofaEventVisitor * data) {
//        if (ImGui::ArrowButton("##UNPAUSE",ImGuiDir_Left)) {
//            data->unpause_end();
//        }
//    }

//    void draw_level(SofaEventVisitor * data, const SofaEventVisitor::TreeGraph * graph) {
//        for (auto it = graph->map.cbegin();it!=graph->map.cend();it++) {
//            ImGui::PushID(it->first.c_str());

//            if (data->getPausedBeginProcess() == NULL) drawPauseBeginCheckBox(data,it->first);
//            else if (data->getPausedProcessName() == it->first) drawBeginPauseResume(data);
//            else drawPauseBeginCheckBox(data,it->first);

//            ImGui::SameLine();
//            std::string text = it->first;// + ":" + std::to_string(graph->ncall);

//            if (ImGui::TreeNode(text.c_str())) {
//                draw_level(data,it->second.get());
//                ImGui::TreePop();
//            }

//            ImGui::SameLine();

//            if (data->getPausedEndProcess() == NULL) drawPauseEndCheckBox(data,it->first);
//            else if (data->getPausedProcessName() == it->first) drawEndPauseResume(data);
//            else drawPauseEndCheckBox(data,it->first);

//            ImGui::PopID();
//        }
//    }

//};

//}

