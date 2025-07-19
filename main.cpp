#include "hk_burn_flash_tool.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    HK_Burn_Flash_Tool w;
    w.show();
    return a.exec();
}
