#pragma once

struct PlantCacheItem
{
    int plantId = 0;
    CString name;
    CString type;
    double tempMin = 0.0, tempMax = 0.0;
    double humiMin = 0.0, humiMax = 0.0;
    int soilMin = 0, soilMax = 0;
    int lightMin = 0, lightMax = 0;
};

class CPlantPageDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CPlantPageDlg)

public:
    CPlantPageDlg(CWnd* pParent = nullptr);
    virtual ~CPlantPageDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_PLANT_PAGE };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()

public:
    CString m_plantName, m_plantType;
    double m_tempMin = 0.0, m_tempMax = 0.0;
    double m_humiMin = 0.0, m_humiMax = 0.0;
    int m_soilMin = 0, m_soilMax = 0;
    int m_lightMin = 0, m_lightMax = 0;

    CListCtrl m_listPlant;

    afx_msg void OnBnClickedBtnPlantLoad();
    afx_msg void OnLvnItemchangedListPlant(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnBnClickedBtnPlantAdd();
    afx_msg void OnBnClickedBtnPlantEdit();
    afx_msg void OnBnClickedBtnPlantDelete();

private:
    CArray<PlantCacheItem, PlantCacheItem&> m_plantCache;
    int m_selectedPlantId = -1;
};