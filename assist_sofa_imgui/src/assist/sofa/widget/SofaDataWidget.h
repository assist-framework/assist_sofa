#pragma once

#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/nodes/DataNode.h>
#include <imgui_internal.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/visual/Utils.h>

namespace assist::sofaplugin {

class SofaVisualParamsWidget : public assist::visual::TBaseWidgetData<std::map<std::string,bool>> {
public:

    SofaVisualParamsWidget(core::BaseData * d)
        : assist::visual::TBaseWidgetData<std::map<std::string,bool>>(d) {}

    void draw(float , float ) override {
        const std::map<std::string,bool> * data = this->getValue();
        if (!data) return;

        ImGui::PushID(this);
        for(auto it=data->begin(); it != data->end(); ++it ) {
            bool b = it->second;
            if (ImGui::Checkbox(it->first.c_str(), &b)) {
                if (auto d = this->beginEdit()) {
                    (*d)[it->first] = b;
                    this->endEdit();
                }
            }
        }
        ImGui::PopID();
    }
};

template<class VecDataTypes,class DataTypes, class T>
class SofaVecDataTypeWidget : public assist::visual::TBaseWidgetData<VecDataTypes> {
public:

    SofaVecDataTypeWidget(core::BaseData * d)
        : assist::visual::TBaseWidgetData<VecDataTypes>(d) {}

    void draw(float /*width*/, float /*height*/) override {
        const VecDataTypes * data = this->getValue();
        if(data == NULL) return;


        const unsigned C = DataTypes::size();

        //        int size = data->size();
        //        if (ImGui::InputInt("Size",&size)) {
        //            if (size<0) size=0;

        //            if (auto d = beginEdit<std::vector<core::Vec<C,T> > >()) {
        //                d->resize(size);
        //                endEdit();
        //            }
        //        }

        const auto & vec_data = (*data);
        if (vec_data.empty()) return;

        //        float column_width = (ImGui::GetContentRegionAvail().x-15)/C;
        //        if (column_width<10) return;

        if (ImGui::BeginTable((char*) this, C,
                              ImGuiTableFlags_SizingStretchSame |
                              ImGuiTableFlags_NoClip |
                              //                          ImGuiTableFlags_ScrollX |
                              ImGuiTableFlags_BordersInnerH |
                              ImGuiTableFlags_BordersOuterH |
                              ImGuiTableFlags_BordersInnerV |
                              ImGuiTableFlags_BordersOuterV)) {

            for (unsigned i = 0; i < data->size(); ++i) {
                ImGui::TableNextRow();

                for (unsigned j = 0; j < C; ++j) {
                    ImGui::TableSetColumnIndex(j);

                    ImGui::PushID(&vec_data[i][j]);
                    //                    ImGui::PushItemWidth(column_width);

                    if(std::is_same_v<double,T>) {
                        double v = vec_data[i][j];
                        if (ImGui::InputDouble("##v", (double *) &v,0.0,0.0,"%.6f",ImGuiInputTextFlags_EnterReturnsTrue)) {
                            if (auto d = this->beginEdit()) {
                                (*d)[i][j] = v;
                                this->endEdit();
                            }
                        }
                    } else if(std::is_same_v<float,T>) {
                        float v = vec_data[i][j];
                        if(ImGui::InputFloat("##v", (float*)  &v,0.0,0.0,"%.6f",ImGuiInputTextFlags_EnterReturnsTrue)) {
                            if (auto d = this->beginEdit()) {
                                (*d)[i][j] = v;
                                this->endEdit();
                            }
                        }
                    } else if(std::is_same_v<int,T> ) {
                        int v = vec_data[i][j];
                        if(ImGui::InputInt("##v", (int*) &v,0,0,ImGuiInputTextFlags_EnterReturnsTrue)) {
                            if (auto d = this->beginEdit()) {
                                (*d)[i][j] = v;
                                this->endEdit();
                            }
                        }
                    } else if(std::is_same_v<unsigned,T> ) {
                        unsigned v = vec_data[i][j];
                        if(ImGui::InputScalar("##v", ImGuiDataType_U32, &v, NULL, NULL, "%u",ImGuiInputTextFlags_EnterReturnsTrue)) {
                            if (auto d = this->beginEdit()) {
                                (*d)[i][j] = v;
                                this->endEdit();
                            }
                        }
                    }

                    //                    ImGui::PopItemWidth();
                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }
    }

};

}

