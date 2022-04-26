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
        }

        m_area->setAttribute( Qt::WA_DeleteOnClose );
        QObject::connect(m_area, &QWidget::destroyed, [=]() { m_area = NULL; } );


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

    SofaTreeWidget(const DataSofaSimulation & simu, QWidget * parent) : QTreeWidget(parent) {
        auto root = simu.getRoot();
        if (root == NULL) return;

        if (sofa::core::objectmodel::BaseNode * node = dynamic_cast<sofa::core::objectmodel::BaseNode *>(root.get()))
            addTreeObjects(node,this->invisibleRootItem());

//        auto objects = root->getContext()->getObjects();//getTreeObjects();

//        for (unsigned i=0;i<objects.size();i++) {
//            new SofaTreeWidgetItem(objects[i], this->invisibleRootItem());
//        }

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

    SofaViewWidget(const DataSofaSimulation & simu, QWidget * parent)
    : QListWidget(parent)
    , m_simulation(simu) {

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
        for(int i = 0; i < count(); ++i){
               QListWidgetItem* list_item = item(i);
               list_item->setFlags(list_item->flags() | Qt::ItemIsUserCheckable);
               if (m_simulation.isVisualActive(i))
                   list_item->setCheckState(Qt::Checked);
               else
                   list_item->setCheckState(Qt::Unchecked);

        }

        QObject::connect(this, SIGNAL(itemChanged(QListWidgetItem*)),
                         this, SLOT(highlightChecked(QListWidgetItem*)));

//        auto view = new QTreeWidgetItem(this->invisibleRootItem());
//        view->setText(0,"View");
//        connect(this, SIGNAL(itemDoubleClicked(QTreeWidgetItem *, int )), this, SLOT(openDataWidow(QTreeWidgetItem *, int )));
    }

public slots:
    void highlightChecked(QListWidgetItem * ){
        for(int i = 0; i < count(); ++i){
            QListWidgetItem* list_item = item(i);
            m_simulation.setVisualFlag(i,
                                       list_item->checkState() == Qt::Checked);
        }
    }

private:
    const DataSofaSimulation & m_simulation;
};

class SofaSimulationWidget : public QTabWidget {
    Q_OBJECT
public:
    typedef Data<DataSofaSimulation> MyData;

    SofaSimulationWidget(flow::qt::DataWidget * parent,const MyData & data) : QTabWidget(parent) {
        SofaTreeWidget * graphTab = new SofaTreeWidget(data.getValue(),this);
        SofaViewWidget * viewTab = new SofaViewWidget(data.getValue(),this);

        addTab(graphTab,"Graph");
        addTab(viewTab,"View");
    }

    void readFromData(const MyData & /*data*/) {}

    void writeToData(MyData & /*data*/) {}

};

}
