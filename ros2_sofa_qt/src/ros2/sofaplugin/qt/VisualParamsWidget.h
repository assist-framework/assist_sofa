#pragma once

#include <ros2/sofaplugin/SofaSimulation.h>
#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <sofa/core/ExecParams.h>
#include <QTreeView>
#include <ros2/flow/qt/DataWidget.h>
#include <QTreeWidgetItem>
#include <sofa/gui/qt/DataWidget.h>
#include <QListWidget>
#include <QScrollArea>
#include <ros2/sofaplugin/gl/SofaSimulationViewer.h>
#include <ros2/sofaplugin/FromSofaData.h>
#include <ros2/sofaplugin/gl/DisplayFlags.h>

namespace ros2::sofaplugin::qt {

class VisualParamsWidget : public QListWidget {
    Q_OBJECT
public:

    typedef Data<sofaplugin::gl::DisplayFlags> MyData;

    VisualParamsWidget(flow::qt::DataWidget * parent,const MyData & /*data*/)
    : QListWidget(parent)
    {
        QStringList strList;
            strList << "All" <<
                       "Visual" <<
                       "VisualModels" <<
                       "Behavior" <<
                       "BehaviorModels" <<
                       "ForceFields" <<
                       "InteractionForceFields" <<
                       "Collision" <<
                       "CollisionModels" <<
                       "BoundingCollisionModels" <<
                       "Mapping" <<
                       "Mappings" <<
                       "MechanicalMappings" <<
                       "Options" <<
                       "AdvancedRendering" <<
                       "WireFrame" <<
                       "Normals";

        addItems(strList);

        QObject::connect(this, &QListWidget::itemChanged,
                         parent, &ros2::flow::qt::DataWidget::setWidgetDirty);
    }


    void readFromData(const MyData & data) {
        const sofaplugin::gl::DisplayFlags & view = data.getValue();
        for(int i = 0; i < count(); ++i){
               QListWidgetItem* list_item = item(i);
               list_item->setFlags(list_item->flags() | Qt::ItemIsUserCheckable);
               if (view.isVisualActive(i))
                   list_item->setCheckState(Qt::Checked);
               else
                   list_item->setCheckState(Qt::Unchecked);

        }
    }

    void writeToData(MyData & data) {
        sofaplugin::gl::DisplayFlags & view = *data.beginEdit();
        for(int i = 0; i < count(); ++i){
            QListWidgetItem* list_item = item(i);
            view.setVisualFlag(i,list_item->checkState() == Qt::Checked);
        }
        data.endEdit();
    }
};

}
