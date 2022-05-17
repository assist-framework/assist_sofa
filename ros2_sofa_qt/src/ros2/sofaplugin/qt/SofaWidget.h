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

namespace ros2::sofaplugin::qt {

class SofaTreeWidgetItem : public QTreeWidgetItem {
public:

    SofaTreeWidgetItem(sofa::core::objectmodel::BaseObject * obj, QTreeWidgetItem *view)
    : QTreeWidgetItem(view)
    , m_object(obj) {
        setText(0,obj->getClassName().c_str());
        m_area = NULL;
    }

    ~SofaTreeWidgetItem() {
        if (m_area) delete m_area;
    }

    void openDataWidow() {
        if (m_area != NULL) return;

        m_area = new QScrollArea(NULL);

        QWidget * dialog = new QWidget(m_area);
        dialog->setLayout(new QVBoxLayout);

        for (unsigned i=0;i<m_object->getDataFields().size();i++) {
            QGroupBox * gbox = new QGroupBox(m_object->getDataFields()[i]->getName().c_str(), dialog);
            gbox->setLayout(new QVBoxLayout);

            sofa::gui::qt::DataWidget::CreatorArgument dwarg;
            dwarg.name =  m_object->getDataFields()[i]->getName();
            dwarg.data = m_object->getDataFields()[i];
            dwarg.parent = gbox;
            dwarg.readOnly = false;//data_->isReadOnly() && flags.READONLY_FLAG);

            auto widget = sofa::gui::qt::DataWidget::CreateDataWidget(dwarg);
            if (widget) gbox->layout()->addWidget(widget);

            dialog->layout()->addWidget(gbox);

            QObject::connect(widget, &sofa::gui::qt::DataWidget::WidgetDirty,[=](bool b) {
                if (! b) return;
                widget->updateDataValue();
            });
        }

//        QPushButton * update = new QPushButton("update",m_area);
//        dialog->layout()->addWidget(update);


        m_area->setAttribute( Qt::WA_DeleteOnClose );
        QObject::connect(m_area, &QWidget::destroyed, [=]() {
            m_area = NULL;
        } );


        m_area->setWidget(dialog);
        m_area->show();
    }

private:
    sofa::core::objectmodel::BaseObject * m_object;
    QScrollArea * m_area;
};

class SofaTreeWidget : public QTreeWidget {
    Q_OBJECT
public:

    typedef Data<SofaSimulation::DataSofaSimulation> MyData;

    SofaTreeWidget(flow::qt::DataWidget * parent,const MyData & data)
    : QTreeWidget(parent) {
        auto root = data.getValue().getRoot();
        if (root == NULL) return;

        if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
            addTreeObjects(node,this->invisibleRootItem());

        connect(this, SIGNAL(itemDoubleClicked(QTreeWidgetItem *, int )), this, SLOT(openDataWidow(QTreeWidgetItem *, int )));
    }

    void addTreeObjects(sofa::core::objectmodel::BaseNode * node,QTreeWidgetItem *view) {

        auto itemctx = new QTreeWidgetItem(view);
        itemctx->setText(0,node->getName().c_str());


        for (unsigned i=0;i<node->getContext()->getObjects(sofa::core::objectmodel::BaseContext::Local).size();i++) {
            new SofaTreeWidgetItem(node->getContext()->getObjects(sofa::core::objectmodel::BaseContext::Local)[i], itemctx);
        }

        for (unsigned i=0;i<node->getChildren().size();i++) {
            addTreeObjects(node->getChildren()[i],itemctx);
        }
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

class SofaViewWidget : public QListWidget {
    Q_OBJECT
public:

    typedef Data<gl::DataViewerSofa> MyData;

    SofaViewWidget(flow::qt::DataWidget * parent,const MyData & /*data*/)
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
        for(int i = 0; i < count(); ++i){
               QListWidgetItem* list_item = item(i);
               list_item->setFlags(list_item->flags() | Qt::ItemIsUserCheckable);
               if (data.getValue().isVisualActive(i))
                   list_item->setCheckState(Qt::Checked);
               else
                   list_item->setCheckState(Qt::Unchecked);

        }
    }

    void writeToData(MyData & data) {
        gl::DataViewerSofa & view = *data.beginEdit();
        for(int i = 0; i < count(); ++i){
            QListWidgetItem* list_item = item(i);
            view.setVisualFlag(i,list_item->checkState() == Qt::Checked);
        }
        data.endEdit();
    }
};

//class DataSofaWidget : public QWidget {
//    Q_OBJECT
//public:
//    typedef Data<FromSofaData::DataSofa> MyData;

//    DataSofaWidget(flow::qt::DataWidget * parent,const MyData & data) : QWidget(parent) {
////        SofaTreeWidget * graphTab = new SofaTreeWidget(data.getValue(),this);
////        SofaViewWidget * viewTab = new SofaViewWidget(data.getValue(),this);

////        addTab(graphTab,"Graph");
////        addTab(viewTab,"View");


//        if (data.getValue().getData() == NULL) return;

//        setLayout(new QVBoxLayout);

//        sofa::gui::qt::DataWidget::CreatorArgument dwarg;
//        dwarg.name = data.getValue().getData()->getName();
//        dwarg.data = data.getValue().getData();
//        dwarg.parent = this;
//        dwarg.readOnly = false;//data_->isReadOnly() && flags.READONLY_FLAG);

//        d_widget = sofa::gui::qt::DataWidget::CreateDataWidget(dwarg);
//        if (d_widget) layout()->addWidget(d_widget);
//    }

//    void readFromData(const MyData & /*data*/) {
//        d_widget->updateWidgetValue();
//    }

//    void writeToData(MyData & /*data*/) {
////        d_widget->writeToData();
//    }

//private:
//    sofa::gui::qt::DataWidget * d_widget;
//};

}
