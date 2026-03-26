#include "pch.h"
#include "PlantClient.h"
#include "PlantClientDlg.h"
#include "PlantPageDlg.h"
#include "afxdialogex.h"
#include "Resource.h"



IMPLEMENT_DYNAMIC(CPlantPageDlg, CDialogEx)

CPlantPageDlg::CPlantPageDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PLANT_PAGE, pParent)
    , m_plantName(_T(""))
    , m_plantType(_T(""))
    , m_tempMin(0.0)
    , m_tempMax(0.0)
    , m_humiMin(0.0)
    , m_humiMax(0.0)
    , m_soilMin(0)
    , m_soilMax(0)
    , m_lightMin(0)
    , m_lightMax(0)
{
}

CPlantPageDlg::~CPlantPageDlg()
{
}

void CPlantPageDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_PLANT, m_listPlant);
    DDX_Text(pDX, IDC_EDIT_PLANT_NAME, m_plantName);
    DDX_Text(pDX, IDC_EDIT_PLANT_TYPE, m_plantType);
    DDX_Text(pDX, IDC_EDIT_TEMP_MIN, m_tempMin);
    DDX_Text(pDX, IDC_EDIT_TEMP_MAX, m_tempMax);
    DDX_Text(pDX, IDC_EDIT_HUMI_MIN, m_humiMin);
    DDX_Text(pDX, IDC_EDIT_HUMI_MAX, m_humiMax);
    DDX_Text(pDX, IDC_EDIT_SOIL_MIN, m_soilMin);
    DDX_Text(pDX, IDC_EDIT_SOIL_MAX, m_soilMax);
    DDX_Text(pDX, IDC_EDIT_LIGHT_MIN, m_lightMin);
    DDX_Text(pDX, IDC_EDIT_LIGHT_MAX, m_lightMax);
}

BEGIN_MESSAGE_MAP(CPlantPageDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_PLANT_LOAD, &CPlantPageDlg::OnBnClickedBtnPlantLoad)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_PLANT, &CPlantPageDlg::OnLvnItemchangedListPlant)
    ON_BN_CLICKED(IDC_BTN_PLANT_ADD, &CPlantPageDlg::OnBnClickedBtnPlantAdd)
    ON_BN_CLICKED(IDC_BTN_PLANT_EDIT, &CPlantPageDlg::OnBnClickedBtnPlantEdit)
    ON_BN_CLICKED(IDC_BTN_PLANT_DELETE, &CPlantPageDlg::OnBnClickedBtnPlantDelete)
END_MESSAGE_MAP()

BOOL CPlantPageDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_listPlant.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    while (m_listPlant.DeleteColumn(0)) {}

    m_listPlant.InsertColumn(0, _T("PlantID"), LVCFMT_LEFT, 70);
    m_listPlant.InsertColumn(1, _T("UserID"), LVCFMT_LEFT, 70);
    m_listPlant.InsertColumn(2, _T("Name"), LVCFMT_LEFT, 120);
    m_listPlant.InsertColumn(3, _T("Type"), LVCFMT_LEFT, 120);
    m_listPlant.InsertColumn(4, _T("CreatedAt"), LVCFMT_LEFT, 150);

    return TRUE;
}

void CPlantPageDlg::OnBnClickedBtnPlantLoad()
{
    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr) { AfxMessageBox(_T("메인 접근 실패")); return; }
    if (!pMain->IsLoggedIn()) { AfxMessageBox(_T("먼저 로그인하세요.")); return; }

    CString response;
    if (!pMain->SendRequest(_T("GET_PLANT_BY_USER"), response)) { AfxMessageBox(_T("식물 목록 요청 실패")); return; }

    int pos = response.Find(_T("["));
    if (pos == -1) { AfxMessageBox(_T("식물 목록 응답 형식 오류")); return; }

    CString json = response.Mid(pos);
    m_listPlant.DeleteAllItems();
    m_plantCache.RemoveAll();

    int count = 0, depth = 0;
    for (int i = 0; i < json.GetLength(); ++i) {
        if (json[i] == _T('{')) { if (depth == 0) count++; depth++; }
        else if (json[i] == _T('}')) depth--;
    }

    auto GetJsonValue = [](const CString& text, const CString& key, int index)->CString {
        CString pattern; pattern.Format(_T("\"%s\":\""), key.GetString());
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
        while (searchPos < text.GetLength() && text[searchPos] == _T(' ')) searchPos++;
        int endPos = searchPos;
        while (endPos < text.GetLength() && text[endPos] != _T(',') && text[endPos] != _T('}') && text[endPos] != _T('\r') && text[endPos] != _T('\n')) endPos++;
        CString value = text.Mid(searchPos, endPos - searchPos); value.Trim(); return value;
        };

    for (int i = 0; i < count; ++i)
    {
        PlantCacheItem item;
        CString plantId = GetJsonValue(json, _T("plant_id"), i);
        CString userId = GetJsonValue(json, _T("user_id"), i);
        item.name = GetJsonValue(json, _T("name"), i);
        item.type = GetJsonValue(json, _T("type"), i);
        item.tempMin = _ttof(GetJsonValue(json, _T("temp_min"), i));
        item.tempMax = _ttof(GetJsonValue(json, _T("temp_max"), i));
        item.humiMin = _ttof(GetJsonValue(json, _T("humi_min"), i));
        item.humiMax = _ttof(GetJsonValue(json, _T("humi_max"), i));
        item.soilMin = _ttoi(GetJsonValue(json, _T("soil_min"), i));
        item.soilMax = _ttoi(GetJsonValue(json, _T("soil_max"), i));
        item.lightMin = _ttoi(GetJsonValue(json, _T("light_min"), i));
        item.lightMax = _ttoi(GetJsonValue(json, _T("light_max"), i));
        item.plantId = _ttoi(plantId);

        int row = m_listPlant.InsertItem(i, plantId);
        m_listPlant.SetItemText(row, 1, userId);
        m_listPlant.SetItemText(row, 2, item.name);
        m_listPlant.SetItemText(row, 3, item.type);
        m_listPlant.SetItemText(row, 4, GetJsonValue(json, _T("created_at"), i));

        m_plantCache.Add(item);
    }
}

void CPlantPageDlg::OnLvnItemchangedListPlant(NMHDR* pNMHDR, LRESULT* pResult)
{
    NM_LISTVIEW* pNMLV = reinterpret_cast<NM_LISTVIEW*>(pNMHDR);

    if ((pNMLV->uChanged & LVIF_STATE) == 0) {
        *pResult = 0;
        return;
    }

    if ((pNMLV->uNewState & LVIS_SELECTED) == 0 || pNMLV->iItem < 0) {
        *pResult = 0;
        return;
    }

    const int row = pNMLV->iItem;
    if (row < 0 || row >= m_plantCache.GetSize()) {
        *pResult = 0;
        return;
    }

    const PlantCacheItem& d = m_plantCache[row];

    m_selectedPlantId = d.plantId;

    m_plantName = d.name;
    m_plantType = d.type;
    m_tempMin = d.tempMin;
    m_tempMax = d.tempMax;
    m_humiMin = d.humiMin;
    m_humiMax = d.humiMax;
    m_soilMin = d.soilMin;
    m_soilMax = d.soilMax;
    m_lightMin = d.lightMin;
    m_lightMax = d.lightMax;

    UpdateData(FALSE);
    *pResult = 0;
}

void CPlantPageDlg::OnBnClickedBtnPlantAdd()
{
    UpdateData(TRUE);

    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr) { AfxMessageBox(_T("메인 접근 실패")); return; }
    if (!pMain->IsLoggedIn()) { AfxMessageBox(_T("먼저 로그인하세요.")); return; }

    m_plantName.Trim();
    m_plantType.Trim();

    if (m_plantName.IsEmpty() || m_plantType.IsEmpty())
    {
        AfxMessageBox(_T("식물 이름과 종류를 입력하세요."));
        return;
    }

    CString request;
    request.Format(_T("ADD_PLANT %d %s %s %.2f %.2f %.2f %.2f %d %d %d %d"),
        pMain->GetUserId(),
        m_plantName.GetString(),
        m_plantType.GetString(),
        m_tempMin, m_tempMax,
        m_humiMin, m_humiMax,
        m_soilMin, m_soilMax,
        m_lightMin, m_lightMax);

    CString response;
    if (!pMain->SendRequest(request, response))
    {
        AfxMessageBox(_T("식물 추가 요청 실패"));
        return;
    }

    if (response.Find(_T("OK")) == -1)
    {
        AfxMessageBox(_T("식물 추가 실패\n") + response);
        return;
    }

    AfxMessageBox(_T("식물이 추가되었습니다."));
    OnBnClickedBtnPlantLoad();
}

void CPlantPageDlg::OnBnClickedBtnPlantEdit()
{
    UpdateData(TRUE);

    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr) { AfxMessageBox(_T("메인 접근 실패")); return; }
    if (!pMain->IsLoggedIn()) { AfxMessageBox(_T("먼저 로그인하세요.")); return; }
    if (m_selectedPlantId <= 0) { AfxMessageBox(_T("수정할 식물을 먼저 선택하세요.")); return; }

    m_plantName.Trim();
    m_plantType.Trim();

    if (m_plantName.IsEmpty() || m_plantType.IsEmpty())
    {
        AfxMessageBox(_T("식물 이름과 종류를 입력하세요."));
        return;
    }

    CString request;
    request.Format(_T("EDIT_PLANT %d %d %s %s %.2f %.2f %.2f %.2f %d %d %d %d"),
        m_selectedPlantId,
        pMain->GetUserId(),
        m_plantName.GetString(),
        m_plantType.GetString(),
        m_tempMin, m_tempMax,
        m_humiMin, m_humiMax,
        m_soilMin, m_soilMax,
        m_lightMin, m_lightMax);

    CString response;
    if (!pMain->SendRequest(request, response))
    {
        AfxMessageBox(_T("식물 수정 요청 실패"));
        return;
    }

    if (response.Find(_T("OK")) == -1)
    {
        AfxMessageBox(_T("식물 수정 실패\n") + response);
        return;
    }

    AfxMessageBox(_T("식물 정보가 수정되었습니다."));
    OnBnClickedBtnPlantLoad();
}

void CPlantPageDlg::OnBnClickedBtnPlantDelete()
{
    CPlantClientDlg* pMain = dynamic_cast<CPlantClientDlg*>(GetParent()->GetParent());
    if (pMain == nullptr) { AfxMessageBox(_T("메인 접근 실패")); return; }
    if (!pMain->IsLoggedIn()) { AfxMessageBox(_T("먼저 로그인하세요.")); return; }
    if (m_selectedPlantId <= 0) { AfxMessageBox(_T("삭제할 식물을 먼저 선택하세요.")); return; }

    if (AfxMessageBox(_T("선택한 식물을 삭제하시겠습니까?"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    CString request;
    request.Format(_T("REMOVE_PLANT %d %d"), m_selectedPlantId, pMain->GetUserId());

    CString response;
    if (!pMain->SendRequest(request, response))
    {
        AfxMessageBox(_T("식물 삭제 요청 실패"));
        return;
    }

    if (response.Find(_T("OK")) == -1)
    {
        AfxMessageBox(_T("식물 삭제 실패\n") + response);
        return;
    }

    m_selectedPlantId = -1;
    m_plantName.Empty();
    m_plantType.Empty();
    m_tempMin = 0.0; m_tempMax = 0.0;
    m_humiMin = 0.0; m_humiMax = 0.0;
    m_soilMin = 0;   m_soilMax = 0;
    m_lightMin = 0;  m_lightMax = 0;
    UpdateData(FALSE);

    AfxMessageBox(_T("식물이 삭제되었습니다."));
    OnBnClickedBtnPlantLoad();
}