// Start of wxWidgets "Hello World" Program
#include <wx/wx.h>
#include "button.h"

class MyApp : public wxApp
{
public:
    bool OnInit() override;
};
 
wxIMPLEMENT_APP(MyApp);
 
class MyFrame : public wxFrame
{
public:
    MyFrame(const wxString& title);
    void OnQuit(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnButtonOK(wxCommandEvent& event);
};
 
void MyFrame::OnAbout(wxCommandEvent& event) {
    wxString msg;
    msg.Printf(wxT("Hello and welcome %s"), wxVERSION_STRING);
    wxMessageBox(msg, wxT("About Minimal"), wxOK | wxICON_INFORMATION, this);
}
void MyFrame::OnQuit(wxCommandEvent& event) {
    Close();
}

MyFrame::MyFrame(const wxString& title) : wxFrame(NULL, wxID_ANY, title) {
    // SetIcon(wxIcon(mondrian_xpm));
    wxMenuBar *menuBar = new wxMenuBar;

    wxMenu *fileMenu = new wxMenu;
    fileMenu->Append(wxID_OPEN, wxT("Open"), wxT(""));
    fileMenu->Append(wxID_EXIT, wxT("Exit"), wxT(""));


    wxMenu *helpMenu = new wxMenu;
    helpMenu->Append(wxID_ABOUT, wxT("About"), wxT(""));


    menuBar->Append(fileMenu, wxT("File"));
    menuBar->Append(helpMenu, wxT("File"));

    Button *btnapp = new Button(wxT("Button"));

    Bind(wxEVT_MENU, &MyFrame::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU, &MyFrame::OnQuit, this, wxID_EXIT);


    SetMenuBar(menuBar);
}



bool MyApp::OnInit()
{
    MyFrame *frame = new MyFrame(wxT("wxWidgets plasma"));
    frame->Show(true);
    return true;
}
