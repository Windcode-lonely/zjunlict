#include "display.h"
#include "visionmodule.h"
#include "parammanager.h"
#include "globaldata.h"
namespace{
const QColor COLOR_BACKGROUND(40,40,40);
const QColor COLOR_AXES(100,100,100);
auto zpm = ZSS::ZParamManager::instance();
template<typename T>
T limitRange(T value, T minValue, T maxValue) {
    return value > maxValue ? maxValue : (value < minValue) ? minValue : value;
}
float MAX_SPEED;// m/s
float LIMIT_SPEED;// m/s
float MAP_WIDTH;
float MAP_HEIGHT;
float max_number;
float min_number;
int DISPLAY_COLUMN;
bool DISPLAY_BALL_SPEED;
bool DISPLAY_CAR_VEL_X;
bool DISPLAY_CAR_VEL_Y;
bool DISPLAY_CAR_VEL;
bool DISPLAY_CAR_X;
bool DISPLAY_CAR_Y;
bool DISPLAY_CAR_ROT_VEL;
bool DISPLAY_CAR_ANG;
float MAX_CAR_VEL;
float MAX_CAR_ROT_VEL;
int id;
bool isBlue;
int team;
float x(float a){return limitRange(a,0.0f,1.0f)*MAP_WIDTH;};
float y(float a){return (1 - limitRange(a - min_number, 0.01f, (max_number - min_number)*0.99f)/(max_number - min_number + 0.00001))*MAP_HEIGHT;};
}
Display::Display(QQuickItem *parent)
    : QQuickPaintedItem (parent)
    , pixmap(nullptr){
    connect(VisionModule::instance(), SIGNAL(needDraw()), this, SLOT(draw()));
    setImplicitWidth(200);
    setImplicitHeight(300);
    pixmap = new QPixmap(QSize(200, 300));
    pixmapPainter.begin(pixmap);
    pixmapPainter.setPen(Qt::NoPen);
    pixmapPainter.setRenderHint(QPainter::HighQualityAntialiasing, true);
    pixmapPainter.setRenderHint(QPainter::TextAntialiasing, true);
    init();
}
void Display::paint(QPainter* painter) {
    painter->drawPixmap(area, *pixmap);
}
void Display::draw() {
    repaint();
}
void Display::init(){
    initAxes();
    repaint();
}
void Display::initAxes(){
    MAX_SPEED = zpm->value("Plot/maxBallSpeed",QVariant(8.0f)).toFloat();// m/s
    LIMIT_SPEED = zpm->value("Plot/limitBallSpeed",QVariant(6.5f)).toFloat();// m/s
    MAP_WIDTH = this->property("width").toReal();
    MAP_HEIGHT = this->property("height").toReal();
    DISPLAY_COLUMN = zpm->value("Plot/horizontLines",QVariant(6)).toInt();
}
void Display::repaint(){

    DISPLAY_BALL_SPEED = zpm->value("Plot/ifBallSpeed",QVariant(true)).toBool();
    DISPLAY_CAR_VEL_X = zpm->value("Plot/ifCarVelX",QVariant(false)).toBool();
    DISPLAY_CAR_VEL_Y = zpm->value("Plot/ifCarVelY",QVariant(false)).toBool();
    DISPLAY_CAR_VEL = zpm->value("Plot/ifCarVel",QVariant(false)).toBool();
    DISPLAY_CAR_ROT_VEL = zpm->value("Plot/ifCarRotVel",QVariant(false)).toBool();
    DISPLAY_CAR_ANG = zpm->value("Plot/ifCarAng",QVariant(false)).toBool();
    DISPLAY_CAR_X = zpm->value("Plot/ifCarX",QVariant(false)).toBool();
    DISPLAY_CAR_Y = zpm->value("Plot/ifCarY",QVariant(false)).toBool();
    MAX_CAR_VEL = zpm->value("Plot/maxCarVel",QVariant(5.0f)).toFloat();
    MAX_CAR_ROT_VEL = zpm->value("Plot/maxCarRotVel",QVariant(12.0f)).toFloat();
    id = zpm->value("Plot/id",QVariant(0)).toInt();
    isBlue = zpm->value("Plot/isBlue",QVariant(true)).toBool();
    
    team = isBlue?0:1;
    if (id<0||id>=PARAM::ROBOTNUM){
        id = 0;
    }

    max_number = 0;
    min_number = 0;
    if(DISPLAY_BALL_SPEED){
        max_number = MAX_SPEED;
    }
    if(DISPLAY_CAR_VEL_X||DISPLAY_CAR_VEL_Y||DISPLAY_CAR_VEL){
        max_number = fmax(max_number,MAX_CAR_VEL);
        min_number = fmin(min_number,-MAX_CAR_VEL);
    }
    if(DISPLAY_CAR_ROT_VEL){
        max_number = fmax(max_number,MAX_CAR_ROT_VEL);
        min_number = fmin(min_number,-MAX_CAR_ROT_VEL);
    }
    if (DISPLAY_CAR_ANG){
        max_number = fmax(max_number,PARAM::Math::PI);
        min_number = fmin(min_number,-PARAM::Math::PI);
    }
    if (DISPLAY_CAR_X){
        max_number = fmax(max_number,PARAM::Field::PITCH_LENGTH/2000.0f);
        min_number = fmin(min_number,-PARAM::Field::PITCH_LENGTH/2000.0f);
    }
    if (DISPLAY_CAR_Y){
        max_number = fmax(max_number,PARAM::Field::PITCH_WIDTH/2000.0f);
        min_number = fmin(min_number,-PARAM::Field::PITCH_WIDTH/2000.0f);
    }

    if(repaint_mutex.try_lock()){
        pixmap->fill(COLOR_BACKGROUND);
        paintAxes();
        paintData();
        this->update(area);
        repaint_mutex.unlock();
    }
}
void Display::paintAxes(){
    pen.setColor(COLOR_AXES);
    pen.setWidth(1);
    pixmapPainter.setPen(pen);
    pixmapPainter.setFont(QFont("Helvetica [Cronyx]"));
    for(int i=0;i<DISPLAY_COLUMN;i++){
        auto height = min_number + (max_number - min_number)/DISPLAY_COLUMN*i;
        pixmapPainter.drawLine(::x(0),::y(height),::x(1),::y(height));
        pixmapPainter.drawText(QPointF(::x(0),::y(height+0.1)),QString::number(height,'g',2));
    }
    
    if (DISPLAY_BALL_SPEED){
        auto height = LIMIT_SPEED;
        pixmapPainter.setPen(Qt::red);
        pixmapPainter.drawLine(::x(0),::y(height),::x(1),::y(height));
        pixmapPainter.drawText(QPointF(::x(0),::y(height+0.1)),QString::number(height,'g',2));
    }
    
}
void Display::paintData(){
    
    auto gd = GlobalData::instance()->maintain;
    
    if (DISPLAY_BALL_SPEED){
        pixmapPainter.setPen(QColor(200,200,200));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto speed = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].ball->velocity.mod();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(speed/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }
            
    if (DISPLAY_CAR_ROT_VEL){
        pixmapPainter.setPen(QColor(184,210,165));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto speed = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].rotateVel;
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(speed));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_VEL_X){
        pixmapPainter.setPen(QColor(184,210,165));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto speed = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].velocity.x();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(speed/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_VEL_Y){
        pixmapPainter.setPen(QColor(177,160,248));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto speed = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].velocity.y();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(speed/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_VEL){
        pixmapPainter.setPen(QColor(112,139,245));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto speed = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].velocity.mod();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(speed/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_ANG){
        pixmapPainter.setPen(QColor(153,184,204));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto ang = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].raw_angle;
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(ang));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_X){
        pixmapPainter.setPen(QColor(194,194,163));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto x = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].pos.x();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(x/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    if (DISPLAY_CAR_Y){
        pixmapPainter.setPen(QColor(194,163,163));
        QPoint lastPoint(::x(0.0f),::y(0.0f));
        QPoint newPoint = lastPoint;
        for(int i=0;i<ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER;i+=1){
            auto y = gd[1+i-ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER].robot[team][id].pos.y();
            newPoint.setX(::x((float)i/ZSS::Athena::Vision::MAINTAIN_STORE_BUFFER));
            newPoint.setY(::y(y/1000.0f));
            pixmapPainter.drawLine(lastPoint,newPoint);
            lastPoint = newPoint;
        }
    }

    

}
void Display::resetSize(int width,int height){
    pixmapPainter.end();
    delete pixmap;
    pixmap = new QPixmap(QSize(this->property("width").toReal(), this->property("height").toReal()));
    pixmapPainter.begin(pixmap);
    area = QRect(0, 0, this->property("width").toReal(), this->property("height").toReal());
    init();
}
