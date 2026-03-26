#include "pch.h"
#include "PlantClient.h"
#include "PlantClientDlg.h"
#include "MonitorPageDlg.h"
#include "afxdialogex.h"
#include "Resource.h"

IMPLEMENT_DYNAMIC(CMonitorPageDlg, CDialogEx)

CMonitorPageDlg::CMonitorPageDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_MONITOR_PAGE, pParent)
{
}

CMonitorPageDlg::~CMonitorPageDlg()
{
}

void CMonitorPageDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_MONITOR_PLANT, m_comboPlant);
    DDX_Text(pDX, IDC_EDIT_RECENT_SENSOR, m_recentSensor);
    DDX_Text(pDX, IDC_EDIT_RECENT_EVENT, m_recentEvent);
    DDX_Control(pDX, IDC_LIST_SENSOR_HISTORY, m_listSensorHistory);
    DDX_Control(pDX, IDC_LIST_EVENT_HISTORY, m_listEventHistory);
    DDX_Control(pDX, IDC_COMBO_SENSOR_DEVICE, m_comboSensorDevice);
}

BEGIN_MESSAGE_MAP(CMonitorPageDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_MONITOR_REFRESH, &CMonitorPageDlg::OnBnClickedBtnMonitorRefresh)
    ON_CBN_SELCHANGE(IDC_COMBO_MONITOR_PLANT, &CMonitorPageDlg::OnCbnSelchangeComboMonitorPlant)
    ON_BN_CLICKED(IDC_BTN_SENSOR_DEVICE_SET, &CMonitorPageDlg::OnBnClickedBtnSensorDeviceSet)
    ON_CBN_DROPDOWN(IDC_COMBO_SENSOR_DEVICE, &CMonitorPageDlg::OnCbnDropdownComboSensorDevice)
END_MESSAGE_MAP()

BOOL CMonitorPageDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_recentSensor = _T("식물을 선택하세요.");
    m_recentEvent = _T("식물을 선택하세요.");
    UpdateData(FALSE);

    m_listSensorHistory.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_listSensorHistory.InsertColumn(0, _T("시간"), LVCFMT_LEFT, 140);
    m_listSensorHistory.InsertColumn(1, _T("온도"), LVCFMT_LEFT, 70);
    m_listSensorHistory.InsertColumn(2, _T("습도"), LVCFMT_LEFT, 70);
    m_listSensorHistory.InsertColumn(3, _T("토양"), LVCFMT_LEFT, 70);
    m_listSensorHistory.InsertColumn(4, _T("조도"), LVCFMT_LEFT, 70);

    m_listEventHistory.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_listEventHistory.InsertColumn(0, _T("시간"), LVCFMT_LEFT, 140);
    m_listEventHistory.InsertColumn(1, _T("이벤트"), LVCFMT_LEFT, 100);
    m_listEventHistory.InsertColumn(2, _T("메시지"), LVCFMT_LEFT, 220);

    LoadSensorDeviceList();
    LoadPlantCombo();
    return TRUE;
}

void CMonitorPageDlg::LoadPlantCombo()
{
    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr || !pMain->IsLoggedIn())
        return;

    CString response;
    if (!pMain->SendRequest(_T("GET_PLANT_BY_USER"), response))
        return;

    int pos = response.Find(_T("["));
    if (pos == -1)
        return;

    CString json = response.Mid(pos);

    m_comboPlant.ResetContent();
    m_plantCache.RemoveAll();
    m_selectedPlantId = -1;

    auto GetJsonValue = [](const CString& text, const CString& key, int index)->CString {
        CString pattern;
        pattern.Format(_T("\"%s\":\""), key.GetString());

        int searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) break;
            searchPos += pattern.GetLength();
        }

        if (searchPos != -1) {
            int endPos = text.Find(_T("\""), searchPos);
            if (endPos != -1) return text.Mid(searchPos, endPos - searchPos);
        }

        pattern.Format(_T("\"%s\":"), key.GetString());
        searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) return _T("");
            searchPos += pattern.GetLength();
        }

        while (searchPos < text.GetLength() && text[searchPos] == _T(' '))
            searchPos++;

        int endPos = searchPos;
        while (endPos < text.GetLength() &&
            text[endPos] != _T(',') &&
            text[endPos] != _T('}') &&
            text[endPos] != _T('\r') &&
            text[endPos] != _T('\n'))
        {
            endPos++;
        }

        CString value = text.Mid(searchPos, endPos - searchPos);
        value.Trim();
        return value;
        };

    int count = 0, depth = 0;
    for (int i = 0; i < json.GetLength(); ++i) {
        if (json[i] == _T('{')) { if (depth == 0) count++; depth++; }
        else if (json[i] == _T('}')) depth--;
    }

    for (int i = 0; i < count; ++i)
    {
        MonitorPlantItem item;
        item.plantId = _ttoi(GetJsonValue(json, _T("plant_id"), i));
        item.name = GetJsonValue(json, _T("name"), i);

        CString display;
        display.Format(_T("%d - %s"), item.plantId, item.name.GetString());

        m_comboPlant.AddString(display);
        m_plantCache.Add(item);
    }

    if (m_plantCache.GetSize() > 0)
    {
        m_comboPlant.SetCurSel(0);
        m_selectedPlantId = m_plantCache[0].plantId;
    }
}

void CMonitorPageDlg::OnCbnSelchangeComboMonitorPlant()
{
    int sel = m_comboPlant.GetCurSel();
    if (sel < 0 || sel >= m_plantCache.GetSize()) {
        m_selectedPlantId = -1;
        return;
    }

    if (m_selectedPlantId != m_plantCache[sel].plantId)

    m_selectedPlantId = m_plantCache[sel].plantId;
}

void CMonitorPageDlg::OnBnClickedBtnMonitorRefresh()
{
    int sel = m_comboPlant.GetCurSel();
    if (sel < 0 || sel >= m_plantCache.GetSize()) {
        m_selectedPlantId = -1;
        AfxMessageBox(_T("식물을 선택하세요."));
        return;
    }

    m_selectedPlantId = m_plantCache[sel].plantId;

    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr || !pMain->IsLoggedIn()) {
        AfxMessageBox(_T("로그인 상태를 확인하세요."));
        return;
    }

    auto ExtractJsonValue = [](const CString& json, LPCTSTR key)->CString
        {
            CString pattern;
            pattern.Format(_T("\"%s\":"), key);

            int s = json.Find(pattern);
            if (s == -1) return _T("");

            s += pattern.GetLength();
            while (s < json.GetLength() && json[s] == _T(' '))
                s++;

            if (s < json.GetLength() && json[s] == _T('\"')) {
                s++;
                int e = json.Find(_T("\""), s);
                if (e == -1) return _T("");
                return json.Mid(s, e - s);
            }

            int e = s;
            while (e < json.GetLength() &&
                json[e] != _T(',') &&
                json[e] != _T('}'))
            {
                e++;
            }

            CString v = json.Mid(s, e - s);
            v.Trim();
            return v;
        };

    CString request, response;
    CString sensorText = _T("데이터 없음");
    CString eventText = _T("데이터 없음");

    request.Format(_T("GET_RECENT_SENSOR_BY_PLANT %d"), m_selectedPlantId);
    if (pMain->SendRequest(request, response) && response.Find(_T("OK")) != -1) {
        int pos = response.Find(_T("{"));
        if (pos != -1) {
            CString json = response.Mid(pos);
            CString temp = ExtractJsonValue(json, _T("temp"));
            CString humi = ExtractJsonValue(json, _T("humi"));
            CString soil = ExtractJsonValue(json, _T("soil"));
            CString light = ExtractJsonValue(json, _T("light"));
            sensorText.Format(_T("T:%s H:%s S:%s L:%s"), temp, humi, soil, light);
        }
    }

    request.Format(_T("GET_RECENT_EVENT_BY_PLANT %d"), m_selectedPlantId);
    response.Empty();
    if (pMain->SendRequest(request, response) && response.Find(_T("OK")) != -1) {
        int pos = response.Find(_T("{"));
        if (pos != -1) {
            CString json = response.Mid(pos);
            CString eventType = ExtractJsonValue(json, _T("event_type"));
            CString message = ExtractJsonValue(json, _T("message"));
            eventText.Format(_T("%s : %s"), eventType, message);
        }
    }

    m_recentSensor = sensorText;
    m_recentEvent = eventText;
    LoadSensorHistory();
    LoadEventHistory();
    UpdateData(FALSE);
}

void CMonitorPageDlg::LoadSensorHistory()
{
    m_listSensorHistory.DeleteAllItems();

    if (m_selectedPlantId <= 0)
        return;

    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr || !pMain->IsLoggedIn())
        return;

    CString request, response;
    request.Format(_T("GET_SENSOR_LIST_BY_PLANT %d 10"), m_selectedPlantId);

    if (!pMain->SendRequest(request, response) || response.Find(_T("OK")) == -1)
        return;

    int pos = response.Find(_T("["));
    if (pos == -1)
        return;

    CString json = response.Mid(pos);

    auto GetJsonValue = [](const CString& text, const CString& key, int index)->CString {
        CString pattern;
        pattern.Format(_T("\"%s\":\""), key);

        int searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) break;
            searchPos += pattern.GetLength();
        }

        if (searchPos != -1) {
            int endPos = text.Find(_T("\""), searchPos);
            if (endPos != -1) return text.Mid(searchPos, endPos - searchPos);
        }

        pattern.Format(_T("\"%s\":"), key);
        searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) return _T("");
            searchPos += pattern.GetLength();
        }

        while (searchPos < text.GetLength() && text[searchPos] == _T(' '))
            searchPos++;

        int endPos = searchPos;
        while (endPos < text.GetLength() &&
            text[endPos] != _T(',') &&
            text[endPos] != _T('}') &&
            text[endPos] != _T('\r') &&
            text[endPos] != _T('\n'))
        {
            endPos++;
        }

        CString value = text.Mid(searchPos, endPos - searchPos);
        value.Trim();
        return value;
        };

    int count = 0, depth = 0;
    for (int i = 0; i < json.GetLength(); ++i) {
        if (json[i] == _T('{')) { if (depth == 0) count++; depth++; }
        else if (json[i] == _T('}')) depth--;
    }

    for (int i = 0; i < count; ++i)
    {
        CString createdAt = GetJsonValue(json, _T("created_at"), i);
        CString temp = GetJsonValue(json, _T("temp"), i);
        CString humi = GetJsonValue(json, _T("humi"), i);
        CString soil = GetJsonValue(json, _T("soil"), i);
        CString light = GetJsonValue(json, _T("light"), i);

        int row = m_listSensorHistory.InsertItem(i, createdAt);
        m_listSensorHistory.SetItemText(row, 1, temp);
        m_listSensorHistory.SetItemText(row, 2, humi);
        m_listSensorHistory.SetItemText(row, 3, soil);
        m_listSensorHistory.SetItemText(row, 4, light);
    }
}

void CMonitorPageDlg::LoadEventHistory()
{
    m_listEventHistory.DeleteAllItems();

    if (m_selectedPlantId <= 0)
        return;

    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr || !pMain->IsLoggedIn())
        return;

    CString request, response;
    request.Format(_T("GET_EVENT_LIST_BY_PLANT %d 10"), m_selectedPlantId);

    if (!pMain->SendRequest(request, response) || response.Find(_T("OK")) == -1)
        return;

    int pos = response.Find(_T("["));
    if (pos == -1)
        return;

    CString json = response.Mid(pos);

    auto GetJsonValue = [](const CString& text, const CString& key, int index)->CString {
        CString pattern;
        pattern.Format(_T("\"%s\":\""), key);

        int searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) break;
            searchPos += pattern.GetLength();
        }

        if (searchPos != -1) {
            int endPos = text.Find(_T("\""), searchPos);
            if (endPos != -1) return text.Mid(searchPos, endPos - searchPos);
        }

        pattern.Format(_T("\"%s\":"), key);
        searchPos = 0;
        for (int i = 0; i <= index; ++i) {
            searchPos = text.Find(pattern, searchPos);
            if (searchPos == -1) return _T("");
            searchPos += pattern.GetLength();
        }

        while (searchPos < text.GetLength() && text[searchPos] == _T(' '))
            searchPos++;

        int endPos = searchPos;
        while (endPos < text.GetLength() &&
            text[endPos] != _T(',') &&
            text[endPos] != _T('}') &&
            text[endPos] != _T('\r') &&
            text[endPos] != _T('\n'))
        {
            endPos++;
        }

        CString value = text.Mid(searchPos, endPos - searchPos);
        value.Trim();

        if (!value.IsEmpty() && value[0] == _T('\"') && value[value.GetLength() - 1] == _T('\"'))
            value = value.Mid(1, value.GetLength() - 2);

        return value;
        };

    int count = 0, depth = 0;
    for (int i = 0; i < json.GetLength(); ++i) {
        if (json[i] == _T('{')) { if (depth == 0) count++; depth++; }
        else if (json[i] == _T('}')) depth--;
    }

    for (int i = 0; i < count; ++i)
    {
        CString createdAt = GetJsonValue(json, _T("created_at"), i);
        CString eventType = GetJsonValue(json, _T("event_type"), i);
        CString message = GetJsonValue(json, _T("message"), i);

        int row = m_listEventHistory.InsertItem(i, createdAt);
        m_listEventHistory.SetItemText(row, 1, eventType);
        m_listEventHistory.SetItemText(row, 2, message);
    }
}

CPlantClientDlg* CMonitorPageDlg::GetMainDlg()
{
    CWnd* pParent = GetParent();
    if (!pParent) return nullptr;

    CWnd* pMain = pParent->GetParent();
    if (!pMain) return nullptr;

    return dynamic_cast<CPlantClientDlg*>(pMain);
}

void CMonitorPageDlg::LoadSensorDeviceList()
{
    m_comboSensorDevice.ResetContent();

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn())
        return;

    CString response;
    if (!pMain->SendRequest(_T("GET_SENSOR_DEVICE_LIST"), response))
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
        m_comboSensorDevice.AddString(path);
        pos = q2 + 1;
    }

    if (m_comboSensorDevice.GetCount() > 0)
        m_comboSensorDevice.SetCurSel(0);
}

void CMonitorPageDlg::OnBnClickedBtnSensorDeviceSet()
{
    int sel = m_comboSensorDevice.GetCurSel();
    if (sel == CB_ERR) {
        AfxMessageBox(_T("센서 장치를 선택하세요."));
        return;
    }

    if (m_selectedPlantId <= 0) {
        AfxMessageBox(_T("먼저 식물을 선택하세요."));
        return;
    }

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn()) {
        AfxMessageBox(_T("먼저 로그인하세요."));
        return;
    }

    CString path, request, response;
    m_comboSensorDevice.GetLBText(sel, path);

    request.Format(_T("SET_SENSOR_DEVICE %s"), path.GetString());
    if (!pMain->SendRequest(request, response)) {
        AfxMessageBox(_T("센서 장치 설정 요청 실패"));
        return;
    }

    if (response.Left(3) != _T("OK "))
    {
        LoadSensorDeviceList();

        if (response.Find(_T("sensor_device_busy")) != -1)
            AfxMessageBox(_T("이미 다른 클라이언트가 사용 중인 센서 장치입니다."));
        else if (response.Find(_T("device_not_found")) != -1)
            AfxMessageBox(_T("선택한 센서 장치를 찾을 수 없습니다."));
        else if (response.Find(_T("invalid_device")) != -1)
            AfxMessageBox(_T("올바르지 않은 센서 장치 경로입니다."));
        else
            AfxMessageBox(_T("센서 장치 설정 실패\n") + response);
        return;
    }

    request.Format(_T("START_SENSOR_STREAM %d"), m_selectedPlantId);
    if (!pMain->SendRequest(request, response)) {
        LoadSensorDeviceList();
        AfxMessageBox(_T("센서 시작 요청 실패"));
        return;
    }

    if (response.Left(3) != _T("OK "))
    {
        LoadSensorDeviceList();
        AfxMessageBox(_T("센서 스트림 시작 실패\n") + response);
        return;
    }

    m_isSensorStreaming = true;
    LoadSensorDeviceList();
    AfxMessageBox(_T("센서 장치 연결 완료"));
}

void CMonitorPageDlg::StopSensorStream()
{
    if (!m_isSensorStreaming)
        return;

    CPlantClientDlg* pMain = GetMainDlg();
    if (!pMain || !pMain->IsLoggedIn()) {
        m_isSensorStreaming = false;
        return;
    }

    CString response;
    pMain->SendRequest(_T("STOP_SENSOR_STREAM"), response);
    m_isSensorStreaming = false;
}

void CMonitorPageDlg::OnCbnDropdownComboSensorDevice()
{
    LoadSensorDeviceList();
}