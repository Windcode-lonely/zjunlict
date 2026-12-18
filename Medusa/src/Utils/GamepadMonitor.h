#ifndef CGAMEPADMONITOR_H
#define CGAMEPADMONITOR_H

#include <singleton.h>
#include <optional>
#include <thread>

#include <QUdpSocket>

enum gamepadInput{
    Nothing,
    Pass,
    QuickPass,
    Chip,
    Shoot,
    Through,
    ChipThrough,
    SimpleMove,
    FastMove,
    TechnicalMove,
};

typedef std::pair< gamepadInput, double > KickInput;
typedef std::pair< gamepadInput, std::pair< double, double >> MoveInput;

class CGamepadMonitor
{
public:
    explicit CGamepadMonitor();
    ~CGamepadMonitor();

    std::optional< KickInput > getKickInput(const int &num) {
        if (num < kickInput.size()) {
            auto temp = kickInput[num];
            if (temp.second) {
                kickInput[num].first = Nothing;
                kickInput[num].second = 0;
            }
            return temp;
        } else {
            return std::nullopt;
        }
    }
    std::optional< MoveInput > getMoveInput(const int &num) {
        if (num < moveInput.size()) {
            return moveInput[num];
        } else {
            return std::nullopt;
        }
    }
    int getLeader() const {
        return Leader;
    }
    int getReceiver() const {
        return Receiver;
    }
    void setLeader(const int &num) {
        Leader = num;
    }
    void setReceiver(const int &num) {
        Receiver = num;
    }
    void switchLeader() {
        int temp = Leader;
        Leader = Receiver;
        Receiver = temp;
    }

private:
    void receiveCmd();

    std::thread* receiveThread;
    QByteArray rx;
    QUdpSocket receiveSocket;

    std::vector< KickInput > kickInput;
    double pressTime;
    std::vector< MoveInput > moveInput;
    int Leader;
    int Receiver;
};

typedef NormalSingleton< CGamepadMonitor > GamepadMonitor;

#endif // CGAMEPADMONITOR_H
