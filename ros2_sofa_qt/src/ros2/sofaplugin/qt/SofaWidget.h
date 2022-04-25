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

namespace ros2::sofaplugin::qt {

class SofaTreeWidgetItem : public QTreeWidgetItem {
public:

    SofaTreeWidgetItem(sofa::core::objectmodel::BaseObject * obj, QTreeWidgetItem *view)
    : QTreeWidgetItem(view)
    , m_object(obj) {
        setText(0,obj->getClassName().c_str());
    }

    void openDataWidow() {
        m_dialog = new QWidget(NULL);
        m_dialog->show();

        m_dialog->setLayout(new QVBoxLayout);


        for (unsigned i=0;i<m_object->getDataFields().size();i++) {
            sofa::gui::qt::DataWidget::CreatorArgument dwarg;
            dwarg.name =  m_object->getDataFields()[i]->getName();
            dwarg.data = m_object->getDataFields()[i];
            dwarg.parent = m_dialog;
            dwarg.readOnly = false;//data_->isReadOnly() && flags.READONLY_FLAG);

            auto widget = sofa::gui::qt::DataWidget::CreateDataWidget(dwarg);
            if (widget)
                m_dialog->layout()->addWidget(widget);
        }
    }

private:
    sofa::core::objectmodel::BaseObject * m_object;
    QWidget * m_dialog;
};

class SofaSimulationWidget : public QTreeWidget {
    Q_OBJECT
public:
    typedef Data<DataSofaSimulation> MyData;

    SofaSimulationWidget(flow::qt::DataWidget * parent,const MyData & data) : QTreeWidget(parent) {
        auto root = data.getValue().getRoot();
        if (root == NULL) return;

        auto objects = root->getTreeObjects();

        for (unsigned i=0;i<objects.size();i++) {
            new SofaTreeWidgetItem(objects[i], this->invisibleRootItem());
        }

        connect(this, SIGNAL(itemDoubleClicked(QTreeWidgetItem *, int )), this, SLOT(openDataWidow(QTreeWidgetItem *, int )));
    }


    void readFromData(const MyData & /*data*/) {}

    void writeToData(MyData & /*data*/) {}

public slots:
    void openDataWidow(QTreeWidgetItem * item, int /*col*/) {
        if (SofaTreeWidgetItem * sofaitem = dynamic_cast<SofaTreeWidgetItem*>(item)) {
            sofaitem->openDataWidow();
        }
    }
};

}
