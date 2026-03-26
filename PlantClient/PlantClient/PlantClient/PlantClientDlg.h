#pragma once

#include "afxcmn.h"
#include "NetworkClient.h"
#include "LoginPageDlg.h"
#include "PlantPageDlg.h"
#include "MonitorPageDlg.h"
#include "WaterPageDlg.h"

class CPlantClientDlg : public CDialogEx
{
public:
    CPlantClientDlg(CWnd* pParent = nullptr);
    bool TryLogin(const CString& loginId, const CString& loginPw, CString& outErrorMessage);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_PLANTCLIENT_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();

    afx_msg void OnDestroy();
    afx_msg void OnTcnSelchangeTabMain(NMHDR* pNMHDR, LRESULT* pResult);
    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon;
    CTabCtrl m_tabMain;
    int m_currentTab;
    bool m_isLoggedIn = false;
    int m_userId = -1;

    CLoginPageDlg   m_loginPage;
    CPlantPageDlg   m_plantPage;
    CMonitorPageDlg m_monitorPage;
    CWaterPageDlg   m_waterPage;

    NetworkClient m_client;

private:
    void InitMainTab();
    void CreateTabPages();
    void ShowCurrentTab(int tabIndex);

    //로컬 함수
    

public:
    bool SendRequest(const CString& request, CString& response);
    NetworkClient& GetClient() { return m_client; }
    bool IsLoggedIn() const { return m_isLoggedIn; }
    int GetUserId() const { return m_userId; }
    bool LoadPlantList(CListCtrl& listCtrl, CString& outErrorMessage);

    int CountJsonObjects(const CString& json);
    CString GetJsonValueCompat(const CString& json, const CString& key, int index = 0);
    bool TrySignup(const CString& loginId, const CString& loginPw, CString& outErrorMessage);
};
