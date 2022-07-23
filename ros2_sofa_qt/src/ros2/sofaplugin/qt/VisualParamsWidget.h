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
#include <ros2/sofaplugin/FromSofaData.h>

namespace ros2::sofaplugin::qt {

class VisualParamsWidget : public QListWidget {
    Q_OBJECT
public:

    typedef Data<std::map<std::string,bool> > MyData;

    VisualParamsWidget(flow::qt::DataWidget * parent,const MyData & /*data*/)
    : QListWidget(parent)
    {
        QObject::connect(this, &QListWidget::itemChanged,
                         parent, &ros2::flow::qt::DataWidget::setWidgetDirty);
    }


    void readFromData(const MyData & data) {
        clear();
        const std::map<std::string,bool> & view = data.getValue();
        for(auto it = view.cbegin(); it!=view.cend();it++){
            QListWidgetItem * item = new QListWidgetItem(it->first.c_str());
            if (it->second) item->setCheckState(Qt::Checked);
            else item->setCheckState(Qt::Unchecked);
            addItem(item);
        }
    }

    void writeToData(MyData & data) {
        std::map<std::string,bool> & view = *data.beginEdit();
        for(int i = 0; i < count(); ++i){
            QListWidgetItem* list_item = item(i);
            view[list_item->text().toStdString()] = (list_item->checkState() == Qt::Checked);
        }
        data.endEdit();
    }
};

}
