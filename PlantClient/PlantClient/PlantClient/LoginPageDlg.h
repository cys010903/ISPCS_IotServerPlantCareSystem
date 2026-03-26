#pragma once

class CPlantClientDlg;

class CLoginPageDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CLoginPageDlg)

public:
    CLoginPageDlg(CWnd* pParent = nullptr);
    virtual ~CLoginPageDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_LOGIN_PAGE };
#endif

protected:

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()

public:
    CString m_loginId;
    CString m_loginPw;
    afx_msg void OnBnClickedBtnLogin();
    afx_msg void OnBnClickedBtnSignup();
};