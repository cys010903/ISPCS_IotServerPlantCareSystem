#pragma once
#include "afxdialogex.h"
#include "afxcmn.h"

class CPlantClientDlg;

class CWaterPageDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CWaterPageDlg)

public:
    CWaterPageDlg(CWnd* pParent = nullptr);
    virtual ~CWaterPageDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_WATER_PAGE };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()

    afx_msg void OnCbnSelchangeComboWaterPlant();
    afx_msg void OnBnClickedBtnWaterRun();

private:
    CPlantClientDlg* GetMainDlg();
    int GetComboPlantId(int sel) const;
    CComboBox m_comboWaterDevice;
public:
    CComboBox m_comboWaterPlant;
    int       m_waterDuration;
    CListCtrl m_listWaterHistory;
    int       m_selectedPlantId = -1;

    void InitWaterHistoryList();
    void LoadPlantCombo();
    void LoadWaterHistory();
    afx_msg void OnCbnDropdownComboWaterDevice();
    afx_msg void OnBnClickedBtnWaterDeviceSet();
    void LoadWaterDeviceList();
};