#include "pch.h"
#include "framework.h"
#include "PlantClient.h"
#include "PlantClientDlg.h"
#include "afxdialogex.h"
#include "Resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPlantClientDlg::CPlantClientDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PLANTCLIENT_DIALOG, pParent)
    , m_currentTab(0)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CPlantClientDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TAB_MAIN, m_tabMain);
}

BEGIN_MESSAGE_MAP(CPlantClientDlg, CDialogEx)
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MAIN, &CPlantClientDlg::OnTcnSelchangeTabMain)
    ON_WM_DESTROY()
END_MESSAGE_MAP()

BOOL CPlantClientDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    InitMainTab();
    CreateTabPages();
    ShowCurrentTab(0);

    if (!m_client.Connect(_T("192.168.0.106"), 9000))
        AfxMessageBox(_T("서버 연결 실패"));

    return TRUE;
}
//로컬 함수
void CPlantClientDlg::InitMainTab()
{
	m_tabMain.InsertItem(0, _T("로그인"));
    m_tabMain.InsertItem(1, _T("식물관리"));
    m_tabMain.InsertItem(2, _T("모니터링"));
    m_tabMain.InsertItem(3, _T("급수"));
    m_tabMain.SetCurSel(0);
    m_currentTab = 0;
}

void CPlantClientDlg::CreateTabPages()
{
    CRect rc;
    m_tabMain.GetClientRect(&rc);

    rc.top += 28;
    rc.left += 4;
    rc.right -= 4;
    rc.bottom -= 4;

    m_loginPage.Create(IDD_LOGIN_PAGE, &m_tabMain);
    m_plantPage.Create(IDD_PLANT_PAGE, &m_tabMain);
    m_monitorPage.Create(IDD_MONITOR_PAGE, &m_tabMain);
    m_waterPage.Create(IDD_WATER_PAGE, &m_tabMain);

    m_loginPage.MoveWindow(&rc);
    m_plantPage.MoveWindow(&rc);
    m_monitorPage.MoveWindow(&rc);
    m_waterPage.MoveWindow(&rc);
}

void CPlantClientDlg::ShowCurrentTab(int tabIndex)
{
    m_loginPage.ShowWindow(SW_HIDE);
    m_plantPage.ShowWindow(SW_HIDE);
    m_monitorPage.ShowWindow(SW_HIDE);
    m_waterPage.ShowWindow(SW_HIDE);

    switch (tabIndex)
    {
    case 0:
        m_loginPage.ShowWindow(SW_SHOW);
        break;
    case 1:
        m_plantPage.ShowWindow(SW_SHOW);
        break;
    case 2:
        m_monitorPage.ShowWindow(SW_SHOW);
        break;
    case 3:
        m_waterPage.ShowWindow(SW_SHOW);
        break;
    default:
        m_loginPage.ShowWindow(SW_SHOW);
        break;
    }
}


int CPlantClientDlg::CountJsonObjects(const CString& json)
{
    int count = 0;
    int depth = 0;

    for (int i = 0; i < json.GetLength(); ++i)
    {
        if (json[i] == _T('{'))
        {
            if (depth == 0)
                count++;
            depth++;
        }
        else if (json[i] == _T('}'))
        {
            depth--;
        }
    }

    return count;
}

CString CPlantClientDlg::GetJsonValueCompat(const CString& json, const CString& key, int index)
{
    CString pattern;
    pattern.Format(_T("\"%s\":\""), key.GetString());

    int searchPos = 0;
    for (int i = 0; i <= index; ++i)
    {
        searchPos = json.Find(pattern, searchPos);
        if (searchPos == -1)
            break;
        searchPos += pattern.GetLength();
    }

    if (searchPos != -1)
    {
        int endPos = json.Find(_T("\""), searchPos);
        if (endPos != -1)
            return json.Mid(searchPos, endPos - searchPos);
    }

    pattern.Format(_T("\"%s\":"), key.GetString());
    searchPos = 0;
    for (int i = 0; i <= index; ++i)
    {
        searchPos = json.Find(pattern, searchPos);
        if (searchPos == -1)
            return _T("");
        searchPos += pattern.GetLength();
    }

    while (searchPos < json.GetLength() && json[searchPos] == _T(' '))
        searchPos++;

    int endPos = searchPos;
    while (endPos < json.GetLength() &&
        json[endPos] != _T(',') &&
        json[endPos] != _T('}') &&
        json[endPos] != _T('\r') &&
        json[endPos] != _T('\n'))
    {
        endPos++;
    }

    CString value = json.Mid(searchPos, endPos - searchPos);
    value.Trim();
    return value;
}
/////



void CPlantClientDlg::OnTcnSelchangeTabMain(NMHDR* pNMHDR, LRESULT* pResult)
{
    int prevTab = m_currentTab;
    int newTab = m_tabMain.GetCurSel();


    m_currentTab = newTab;
    ShowCurrentTab(m_currentTab);

    if (m_isLoggedIn)
    {
        if (m_currentTab == 2)
        {
            m_monitorPage.LoadPlantCombo();
            m_monitorPage.LoadSensorDeviceList();
        }
        else if (m_currentTab == 3)
        {
            m_waterPage.LoadPlantCombo();
            m_waterPage.LoadWaterDeviceList();
        }
    }

    *pResult = 0;
}

bool CPlantClientDlg::SendRequest(const CString& request, CString& response)
{
    return m_client.SendCommand(request + _T("\n"), response);
}

void CPlantClientDlg::OnDestroy()
{
    m_client.Close();
    CDialogEx::OnDestroy();
}

void CPlantClientDlg::OnOK()
{
}

void CPlantClientDlg::OnCancel()
{
    CDialogEx::OnCancel();
}

bool CPlantClientDlg::TryLogin(const CString& loginId, const CString& loginPw, CString& outErrorMessage)
{
    outErrorMessage.Empty();

    CString reqId = loginId;
    CString reqPw = loginPw;
    reqId.Trim();
    reqPw.Trim();

    if (reqId.IsEmpty() || reqPw.IsEmpty())
    {
        outErrorMessage = _T("로그인 ID와 비밀번호를 입력하세요.");
        return false;
    }

    CString request;
    request.Format(_T("LOGIN %s %s"), reqId.GetString(), reqPw.GetString());

    CString response;
    if (!SendRequest(request, response))
    {
        outErrorMessage = _T("로그인 요청 실패");
        return false;
    }

    if (response.Find(_T("OK")) == -1)
    {
        outErrorMessage = _T("로그인 실패\n") + response;
        m_isLoggedIn = false;
        m_userId = -1;
        return false;
    }

    int pos = response.Find(_T("\"user_id\":"));
    if (pos < 0)
    {
        outErrorMessage = _T("로그인 응답 파싱 실패");
        m_isLoggedIn = false;
        m_userId = -1;
        return false;
    }

    CString tail = response.Mid(pos + 10);
    int userId = _ttoi(tail);
    if (userId <= 0)
    {
        outErrorMessage = _T("잘못된 사용자 정보");
        m_isLoggedIn = false;
        m_userId = -1;
        return false;
    }

    m_isLoggedIn = true;
    m_userId = userId;

    m_monitorPage.LoadPlantCombo();
    m_monitorPage.LoadSensorDeviceList();
    m_waterPage.LoadPlantCombo();
    m_waterPage.LoadWaterDeviceList();

    return true;
}
bool CPlantClientDlg::LoadPlantList(CListCtrl& listCtrl, CString& outErrorMessage)
{
    outErrorMessage.Empty();

    if (!m_isLoggedIn || m_userId <= 0)
    {
        outErrorMessage = _T("먼저 로그인하세요.");
        return false;
    }

    CString response;
    if (!SendRequest(_T("GET_PLANT_BY_USER"), response))
    {
        outErrorMessage = _T("식물 목록 요청 실패");
        return false;
    }

    int pos = response.Find(_T("["));
    if (pos == -1)
    {
        outErrorMessage = _T("식물 목록 응답 형식 오류\n") + response;
        return false;
    }

    CString json = response.Mid(pos);
    listCtrl.DeleteAllItems();

    int count = CountJsonObjects(json);
    for (int i = 0; i < count; ++i)
    {
        CString plantId = GetJsonValueCompat(json, _T("plant_id"), i);
        CString userId = GetJsonValueCompat(json, _T("user_id"), i);
        CString name = GetJsonValueCompat(json, _T("name"), i);
        CString type = GetJsonValueCompat(json, _T("type"), i);
        CString tempMin = GetJsonValueCompat(json, _T("temp_min"), i);
        CString tempMax = GetJsonValueCompat(json, _T("temp_max"), i);
        CString humiMin = GetJsonValueCompat(json, _T("humi_min"), i);
        CString humiMax = GetJsonValueCompat(json, _T("humi_max"), i);
        CString soilMin = GetJsonValueCompat(json, _T("soil_min"), i);
        CString soilMax = GetJsonValueCompat(json, _T("soil_max"), i);
        CString lightMin = GetJsonValueCompat(json, _T("light_min"), i);
        CString lightMax = GetJsonValueCompat(json, _T("light_max"), i);
        CString createdAt = GetJsonValueCompat(json, _T("created_at"), i);

        if (plantId.IsEmpty())
            plantId = GetJsonValueCompat(json, _T("id"), i);

        int row = listCtrl.InsertItem(i, plantId);
        listCtrl.SetItemText(row, 1, userId);
        listCtrl.SetItemText(row, 2, name);
        listCtrl.SetItemText(row, 3, type);
        listCtrl.SetItemText(row, 4, createdAt);
    }

    return true;
}

bool CPlantClientDlg::TrySignup(const CString& loginId, const CString& loginPw, CString& outErrorMessage)
{
    outErrorMessage.Empty();

    CString reqId = loginId;
    CString reqPw = loginPw;
    reqId.Trim();
    reqPw.Trim();

    if (reqId.IsEmpty() || reqPw.IsEmpty())
    {
        outErrorMessage = _T("회원가입 ID와 비밀번호를 입력하세요.");
        return false;
    }

    CString request;
    request.Format(_T("ADD_USER %s %s %s"),
        reqId.GetString(),
        reqPw.GetString(),
        reqId.GetString());

    CString response;
    if (!SendRequest(request, response))
    {
        outErrorMessage = _T("회원가입 요청 실패");
        return false;
    }

    if (response.Find(_T("OK")) == -1)
    {
        outErrorMessage = _T("회원가입 실패\n") + response;
        return false;
    }

    return true;
}

