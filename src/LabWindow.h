struct LabWindow : DocumentWindow {
    LabWindow(Processor &p) : DocumentWindow("DS BOY   /   NOTE LAB", ink, closeButton) {
        setUsingNativeTitleBar(true);
        setContentOwned(new Lab(p), true);
        setResizable(true, true);
        setResizeLimits(850, 500, 2200, 1500);
        centreWithSize(1050, 700);
    }
    void closeButtonPressed() override { setVisible(false); }
};
