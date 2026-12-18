#ifndef _PARAM_COMPLIANCE_H_
#define _PARAM_COMPLIANCE_H_

#include <QString>
#include <vector>

struct ParamCheck {
    QString name;
    bool actualValue;
    bool expectedValue;
};

class CParamCompliance {
public:
    CParamCompliance();
    ~CParamCompliance();
    void display();

private:
    std::vector<ParamCheck> _params;
    void addCheck(const QString& name, bool expectedValue);
};

void checkMatchParamCompliance();

#endif // _PARAM_COMPLIANCE_H_