#include "pch.h"
#include "PlantClient.h"
#include "LoginPageDlg.h"
#include "PlantClientDlg.h"
#include "afxdialogex.h"
#include "Resource.h"

IMPLEMENT_DYNAMIC(CLoginPageDlg, CDialogEx)

CLoginPageDlg::CLoginPageDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_LOGIN_PAGE, pParent)
    , m_loginId(_T(""))
    , m_loginPw(_T(""))
{
}

CLoginPageDlg::~CLoginPageDlg()
{
}

void CLoginPageDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_LOGIN_ID, m_loginId);
    DDX_Text(pDX, IDC_EDIT_LOGIN_PW, m_loginPw);
}

BEGIN_MESSAGE_MAP(CLoginPageDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_LOGIN, &CLoginPageDlg::OnBnClickedBtnLogin)
    ON_BN_CLICKED(IDC_BTN_SIGNUP, &CLoginPageDlg::OnBnClickedBtnSignup)
END_MESSAGE_MAP()

BOOL CLoginPageDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    return TRUE;
}

void CLoginPageDlg::OnBnClickedBtnLogin()
{
    UpdateData(TRUE);

    m_loginId.Trim();
    m_loginPw.Trim();

    if (m_loginId.IsEmpty() || m_loginPw.IsEmpty())
    {
        AfxMessageBox(_T("로그인 ID와 비밀번호를 입력하세요."));
        return;
    }

    CPlantClientDlg* pMain = (CPlantClientDlg*)GetParent()->GetParent();
    if (pMain == nullptr)
    {
        AfxMessageBox(_T("메인 다이얼로그 접근 실패"));
        return;
    }

    CString errorMessage;
    if (!pMain->TryLogin(m_loginId, m_loginPw, errorMessage))
    {
        AfxMessageBox(errorMessage);
        return;
    }

    AfxMessageBox(_T("로그인 성공"));
}

void CLoginPageDlg::OnBnClickedBtnSignup()
{
    UpdateData(TRUE);
    m_loginId.Trim();
    m_loginPw.Trim();

    if (m_loginId.IsEmpty() || m_loginPw.IsEmpty()) {
        AfxMessageBox(_T("회원가입 ID와 비밀번호를 입력하세요."));
        return;
    }

    CPlantClientDlg* pMain = (CPlantClientDlg*)GetParent()->GetParent();
    if (!pMain) { AfxMessageBox(_T("메인 창 접근 실패")); return; }

    CString errorMessage;
    if (!pMain->TrySignup(m_loginId, m_loginPw, errorMessage)) {
        AfxMessageBox(errorMessage);
        return;
    }

    AfxMessageBox(_T("회원가입 성공"));
}