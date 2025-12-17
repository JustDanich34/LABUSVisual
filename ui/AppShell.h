#ifndef APPSHELL_H
#define APPSHELL_H

#include <QHash>
#include <QWidget>

class ClubState;
class QListWidget;
class QLabel;
class QStackedWidget;

class AppShell : public QWidget
{
    Q_OBJECT
public:
    explicit AppShell(ClubState *state, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private:
    enum class PageId {
        // Admin
        AdminSearch,
        AdminSessions,
        AdminComputers,
        AdminRates,
        AdminReports,

        // Client
        ClientBooking
    };

    void setupUi();
    void buildPages();
    void addNavItem(const QString &text, PageId id);
    void setCurrent(PageId id);

    ClubState *state;

    QListWidget *navList;
    QLabel *userLabel;
    QStackedWidget *stack;

    QHash<PageId, int> pageIndex;
};

#endif // APPSHELL_H
