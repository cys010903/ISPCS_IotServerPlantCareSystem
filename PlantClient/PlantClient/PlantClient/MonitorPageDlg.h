#pragma once

struct MonitorPlantItem
{
    int plantId = 0;
    CString name;
};

class CMonitorPageDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CMonitorPageDlg)

public:
    CMonitorPageDlg(CWnd* pParent = nullptr);
    virtual ~CMonitorPageDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_MONITOR_PAGE };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()

public:
    afx_msg void OnBnClickedBtnMonitorRefresh();
    afx_msg void OnCbnSelchangeComboMonitorPlant();
    void LoadPlantCombo();
    void LoadSensorDeviceList();
    afx_msg void OnBnClickedBtnSensorDeviceSet();
    bool m_isSensorStreaming = false;
    void StopSensorStream();
private:
    CComboBox m_comboPlant;
    CString m_recentSensor;
    CString m_recentEvent;
    CListCtrl m_listSensorHistory;
    CListCtrl m_listEventHistory;
    void LoadSensorHistory();
    void LoadEventHistory();
    CComboBox m_comboSensorDevice;
    CPlantClientDlg* GetMainDlg();
    afx_msg void OnCbnDropdownComboSensorDevice();
    CArray<MonitorPlantItem, MonitorPlantItem&> m_plantCache;
    int m_selectedPlantId = -1;

private:
    
};