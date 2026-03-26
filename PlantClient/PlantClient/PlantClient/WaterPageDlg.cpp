#include "pch.h"
#include "PlantClient.h"
#include "PlantClientDlg.h"
#include "WaterPageDlg.h"
#include "afxdialogex.h"
#include "Resource.h"

IMPLEMENT_DYNAMIC(CWaterPageDlg, CDialogEx)

CWaterPageDlg::CWaterPageDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_WATER_PAGE, pParent)
    , m_waterDuration(0)
{
}

CWaterPageDlg::~CWaterPageDlg()
{
}

void CWaterPageDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);

    DDX_Control(pDX, IDC_COMBO_WATER_DEVICE, m_comboWaterDevice);
    DDX_Control(pDX, IDC_COMBO_WATER_PLANT, m_comboWaterPlant);
    DDX_Text(pDX, IDC_EDIT_WATER_DURATION, m_waterDuration);
    DDX_Control(pDX, IDC_LIST_WATER_HISTORY, m_listWaterHistory);
}

BEGIN_MESSAGE_MAP(CWaterPageDlg, CDialogEx)
    ON_CBN_SELCHANGE(IDC_COMBO_WATER_PLANT, &CWaterPageDlg::OnCbnSelchangeComboWaterPlant)
    ON_BN_CLICKED(IDC_BTN_WATER_RUN, &CWaterPageDlg::OnBnClickedBtnWaterRun)
    ON_BN_CLICKED(IDC_BTN_WATER_DEVICE_SET, &CWaterPageDlg::OnBnClickedBtnWaterDeviceSet)
    ON_CBN_DROPDOWN(IDC_COMBO_WATER_DEVICE, &CWaterPageDlg::OnCbnDropdownComboWaterDevice)
END_MESSAGE_MAP()

BOOL CWaterPageDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    InitWaterHistoryList();
    LoadWaterDeviceList();
    return TRUE;
}

void CWaterPageDlg::InitWaterHistoryList()
{
    m_listWaterHistory.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    while (m_listWaterHistory.DeleteColumn(0))
    {
    }

    m_listWaterHistory.InsertColumn(0, _T("시간"), LVCFMT_LEFT, 140);
    m_listWaterHistory.InsertColumn(1, _T("식물ID"), LVCFMT_LEFT, 70);
    m_listWaterHistory.InsertColumn(2, _T("이벤트"), LVCFMT_LEFT, 100);
    m_listWaterHistory.InsertColumn(3, _T("메시지"), LVCFMT_LEFT, 220);
}

CPlantClientDlg* CWaterPageDlg::GetMainDlg()
{
    CWnd* pParent = GetParent();
    if (!pParent) return nullptr;

    CWnd* pMain = pParent->GetParent();
    if (!pMain) return nullptr;

    return dynamic_cast<CPlantClientDlg*>(pMain);
}

int CWaterPageDlg::GetComboPlantId(int sel) const
{
    if (sel < 0)
        return -1;

    return (int)m_comboWaterPlant.GetItemData(sel);
}

void CWaterPageDlg::LoadPlantCombo()
{
    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn())
        return;

    CString response;
    if (!pMain->SendRequest(_T("GET_PLANT_BY_USER"), response))
        return;

    int pos = response.Find(_T("["));
    if (pos < 0)
        return;

    CString json = response.Mid(pos);

    m_comboWaterPlant.ResetContent();
    m_selectedPlantId = -1;
    m_listWaterHistory.DeleteAllItems();

    int count = pMain->CountJsonObjects(json);
    for (int i = 0; i < count; ++i)
    {
        CString plantIdStr = pMain->GetJsonValueCompat(json, _T("plant_id"), i);
        CString name = pMain->GetJsonValueCompat(json, _T("name"), i);

        int plantId = _ttoi(plantIdStr);
        if (plantId <= 0)
            continue;

        CString display;
        display.Format(_T("%s"), name.GetString());

        int idx = m_comboWaterPlant.AddString(display);
        m_comboWaterPlant.SetItemData(idx, (DWORD_PTR)plantId);
    }

    if (m_comboWaterPlant.GetCount() > 0)
    {
        m_comboWaterPlant.SetCurSel(0);
        m_selectedPlantId = GetComboPlantId(0);
        LoadWaterHistory();
    }
}

void CWaterPageDlg::LoadWaterHistory()
{
    m_listWaterHistory.DeleteAllItems();

    if (m_selectedPlantId <= 0)
        return;

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn())
        return;

    CString request;
    request.Format(_T("GET_EVENT_LIST_BY_PLANT %d 20"), m_selectedPlantId);

    CString response;
    if (!pMain->SendRequest(request, response))
        return;

    int pos = response.Find(_T("["));
    if (pos < 0)
        return;

    CString json = response.Mid(pos);
    int count = pMain->CountJsonObjects(json);
    int row = 0;

    for (int i = 0; i < count; ++i)
    {
        CString plantId = pMain->GetJsonValueCompat(json, _T("plant_id"), i);
        CString eventType = pMain->GetJsonValueCompat(json, _T("event_type"), i);
        CString message = pMain->GetJsonValueCompat(json, _T("message"), i);
        CString createdAt = pMain->GetJsonValueCompat(json, _T("created_at"), i);

        if (eventType.Find(_T("WATER")) == -1)
            continue;

        int item = m_listWaterHistory.InsertItem(row, createdAt);
        m_listWaterHistory.SetItemText(item, 1, plantId);
        m_listWaterHistory.SetItemText(item, 2, eventType);
        m_listWaterHistory.SetItemText(item, 3, message);
        row++;
    }
}

void CWaterPageDlg::OnCbnSelchangeComboWaterPlant()
{
    int sel = m_comboWaterPlant.GetCurSel();
    m_selectedPlantId = GetComboPlantId(sel);
    LoadWaterHistory();
}

void CWaterPageDlg::OnBnClickedBtnWaterRun()
{
    UpdateData(TRUE);

    if (m_selectedPlantId <= 0)
    {
        AfxMessageBox(_T("식물을 선택하세요."));
        return;
    }

    if (m_waterDuration <= 0)
    {
        AfxMessageBox(_T("급수 시간을 입력하세요."));
        return;
    }

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn())
    {
        AfxMessageBox(_T("먼저 로그인하세요."));
        return;
    }

    CString request;
    request.Format(_T("WATER_PLANT %d %d"), m_selectedPlantId, m_waterDuration);

    CString response;
    if (!pMain->SendRequest(request, response))
    {
        AfxMessageBox(_T("급수 요청 실패"));
        return;
    }

    if (response.Find(_T("OK")) == -1)
    {
        AfxMessageBox(_T("급수 요청 실패\n") + response);
        return;
    }

    AfxMessageBox(_T("급수 요청 완료"));
    LoadWaterHistory();
}

void CWaterPageDlg::LoadWaterDeviceList()
{
    m_comboWaterDevice.ResetContent();

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn())
        return;

    CString response;
    if (!pMain->SendRequest(_T("GET_WATER_DEVICE_LIST"), response))
        return;

    if (response.Left(3) != _T("OK "))
        return;

    int start = response.Find(_T('['));
    int end = response.ReverseFind(_T(']'));
    if (start < 0 || end < 0 || end <= start)
        return;

    CString body = response.Mid(start + 1, end - start - 1);
    int pos = 0;

    while (pos >= 0) {
        int q1 = body.Find(_T('"'), pos);
        if (q1 < 0) break;
        int q2 = body.Find(_T('"'), q1 + 1);
        if (q2 < 0) break;

        CString path = body.Mid(q1 + 1, q2 - q1 - 1);
        m_comboWaterDevice.AddString(path);
        pos = q2 + 1;
    }

    if (m_comboWaterDevice.GetCount() > 0)
        m_comboWaterDevice.SetCurSel(0);
}

void CWaterPageDlg::OnBnClickedBtnWaterDeviceSet()
{
    int sel = m_comboWaterDevice.GetCurSel();
    if (sel == CB_ERR) {
        AfxMessageBox(_T("모터 장치를 선택하세요."));
        return;
    }

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn()) {
        AfxMessageBox(_T("먼저 로그인하세요."));
        return;
    }

    CString path, request, response;
    m_comboWaterDevice.GetLBText(sel, path);
    request.Format(_T("SET_WATER_DEVICE %s"), path.GetString());

    if (!pMain->SendRequest(request, response)) {
        AfxMessageBox(_T("모터 장치 설정 요청 실패"));
        return;
    }

    if (response.Left(3) != _T("OK "))
    {
        LoadWaterDeviceList();

        if (response.Find(_T("water_device_busy")) != -1)
            AfxMessageBox(_T("이미 다른 클라이언트가 사용 중인 모터 장치입니다."));
        else if (response.Find(_T("device_not_found")) != -1)
            AfxMessageBox(_T("선택한 모터 장치를 찾을 수 없습니다."));
        else if (response.Find(_T("invalid_device")) != -1)
            AfxMessageBox(_T("올바르지 않은 모터 장치 경로입니다."));
        else
            AfxMessageBox(_T("모터 장치 설정 실패\n") + response);
        return;
    }

    LoadWaterDeviceList();
    AfxMessageBox(_T("모터 장치 설정 완료"));
}

void CWaterPageDlg::OnCbnDropdownComboWaterDevice()
{
    LoadWaterDeviceList();
}