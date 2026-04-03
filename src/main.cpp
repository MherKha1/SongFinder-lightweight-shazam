/**
 * @file main.cpp
 * @brief Implementation of the GUI
 * @version 3.0
 * @author Alaan Ismail
 * @author Sachin Singh
*/
#include "App.h"
#include "AppButton.h"

#include <wx/choice.h>
#include <wx/dcbuffer.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/timer.h>
#include <wx/utils.h>
#include <wx/wx.h>

#include <chrono>
#include <string>
#include <vector>

namespace {

/**
 * @brief Builds the path to an image stored in the project's img folder.
 *
 * This helper assumes the application is launched from the project root and
 * that all GUI image assets live directly inside the img/ directory.
 *
 * @param imageName File name of the target image.
 * @return The relative path to the requested image inside the img folder.
 */
wxString FindImagePath(const wxString& imageName) {
    return "img/" + imageName;
}

/**
 * @class LaunchPanel
 * @brief Displays the application's launch screen background and start button.
 * 
 * The LaunchPanel renders the starting screen image and provides the button
 * in the middle that transitions the user from the launch screen to the main
 * application UI. The panel uses custom painting so the background image scales.
 */
class LaunchPanel : public wxPanel {
public:
    /**
     * @brief Constructs the launch panel and initializes its background and controls.
     *
     * The constructor creates the custom start button, its layout,
     * loads the launch background image if available.
     *
     * @param parent Parent window that owns this panel
     */
    explicit LaunchPanel(wxWindow* parent)
        : wxPanel(parent, wxID_ANY),
          launchButton_(new AppButton(this, wxID_ANY, "Start")) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        wxFont launchButtonFont = launchButton_->GetFont();
        launchButtonFont.SetPointSize(launchButtonFont.GetPointSize() + 5);
        launchButtonFont.SetWeight(wxFONTWEIGHT_BOLD);
        launchButton_->SetFont(launchButtonFont);

        wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
        rootSizer->AddStretchSpacer(7);

        wxBoxSizer* buttonRow = new wxBoxSizer(wxHORIZONTAL);
        buttonRow->AddStretchSpacer();
        buttonRow->Add(launchButton_, 0, wxALIGN_CENTER);
        buttonRow->AddStretchSpacer();

        rootSizer->Add(buttonRow, 0, wxEXPAND);
        rootSizer->AddStretchSpacer(3);
        SetSizer(rootSizer);

        const wxString imagePath = FindImagePath("StartingScreenSongFinder.png");
        if (!imagePath.empty()) {
            backgroundImage_.LoadFile(imagePath, wxBITMAP_TYPE_PNG);
        }

        Bind(wxEVT_PAINT, &LaunchPanel::OnPaint, this);
    }

    /**
     * @brief Returns the launch button shown on the splash screen
     *
     * @return Pointer to the panel's start button
     */
    AppButton* GetLaunchButton() const {
        return launchButton_;
    }

private:
    wxImage backgroundImage_;
    AppButton* launchButton_;

    /**
     * @brief Paints the start screen background image or a fallback fill color
     * 
     * The image is first scaled to match the current panel size. If the launch
     * image cannot be loaded, the panel draws a solid colour background instead.
     *
     * @param event Paint event emitted by wxWidgets.
     */
    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        dc.Clear();

        const wxSize panelSize = GetClientSize();
        if (panelSize.x <= 0 || panelSize.y <= 0) {
            return;
        }

        if (backgroundImage_.IsOk()) {
            wxBitmap scaledBitmap(backgroundImage_.Scale(panelSize.x, panelSize.y, wxIMAGE_QUALITY_HIGH));
            dc.DrawBitmap(scaledBitmap, 0, 0, false);
            return;
        }

        dc.SetBrush(wxBrush(wxColour(18, 24, 38)));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawRectangle(GetClientRect());
    }

};

/**
 * @class AppBackgroundPanel
 * @brief Paints the background image used behind the main application interface.
 * 
 * AppBackgroundPanel is the container for the actual application UI. It draws
 * the menu background image at a scaled size and refreshes itself on resizes so
 * the background continues to fill the available space.
 */
class AppBackgroundPanel : public wxPanel {
public:
    /**
     * @brief Constructs the main application background panel.
     *
     * @param parent Parent window that owns this panel.
     */
    explicit AppBackgroundPanel(wxWindow* parent)
        : wxPanel(parent, wxID_ANY) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);

        const wxString imagePath = FindImagePath("MenuBackground.png");
        if (!imagePath.empty()) {
            backgroundImage_.LoadFile(imagePath, wxBITMAP_TYPE_PNG);
        }

        Bind(wxEVT_PAINT, &AppBackgroundPanel::OnPaint, this);
        Bind(wxEVT_SIZE, &AppBackgroundPanel::OnSize, this);
    }

private:
    wxImage backgroundImage_;

    /**
     * @brief Paints the main application background image or a fallback color
     * 
     * The loaded menu background is scaled to fit the panel, if the image
     * cannot be loaded, the panel draws a solid colour background instead
     *
     * @param event Paint event emitted by wxWidgets
     */
    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        dc.Clear();

        const wxSize panelSize = GetClientSize();
        if (panelSize.x <= 0 || panelSize.y <= 0) {
            return;
        }

        if (backgroundImage_.IsOk()) {
            wxBitmap scaledBitmap(backgroundImage_.Scale(panelSize.x, panelSize.y, wxIMAGE_QUALITY_HIGH));
            dc.DrawBitmap(scaledBitmap, 0, 0, false);
            return;
        }

        dc.SetBrush(wxBrush(wxColour(18, 24, 38)));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawRectangle(GetClientRect());
    }

    /**
     * @brief Refreshes the panel when its size changes
     *
     * @param event Size event emitted by wxWidgets.
     */
    void OnSize(wxSizeEvent& event) {
        Refresh();
        event.Skip();
    }
};

}  //namespace

/**
 * @class SongIdentifierFrame
 * @brief Hosts the application's launch screen and main song-identification interface.
 * 
 * Owns the high-level GUI flow for the appliccation. It manages the
 * transition between the launch screen and main interface, displays
 * session information, and relays user commands to the core App controller.
 */
class SongIdentifierFrame : public wxFrame {
public:
    /**
     * @brief Constructs the main application frame and connects all UI event handlers.
     * 
     * The construcctor creates the launch screen and panels, builds the main
     * interface, binds button and timer events, and overall prepares the frame
     * for display to the user.
     */
    SongIdentifierFrame()
        : wxFrame(nullptr, wxID_ANY, "Song Identifier", wxDefaultPosition, wxSize(900, 600)),
          app_("songs.db"),
          recordingTimer_(this),
          launchPanel_(nullptr),
          appPanel_(nullptr),
          micChoice_(nullptr),
          titleInput_(nullptr),
          artistInput_(nullptr),
          outputLog_(nullptr),
          elapsedValue_(nullptr),
          lastMatchTitleValue_(nullptr),
          lastMatchArtistValue_(nullptr),
          lastMatchIdValue_(nullptr),
          startButton_(nullptr),
          stopButton_(nullptr),
          identifyButton_(nullptr),
          addSongButton_(nullptr),
          refreshMicButton_(nullptr),
          applyMicButton_(nullptr) {
        wxBoxSizer* frameSizer = new wxBoxSizer(wxVERTICAL);

        launchPanel_ = new LaunchPanel(this);
        appPanel_ = new AppBackgroundPanel(this);

        BuildAppUi(appPanel_);

        frameSizer->Add(launchPanel_, 1, wxEXPAND);
        frameSizer->Add(appPanel_, 1, wxEXPAND);
        SetSizer(frameSizer);

        appPanel_->Hide();

        //Bind button commands
        launchPanel_->GetLaunchButton()->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnEnterApp, this);
        refreshMicButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnRefreshMicrophones, this);
        applyMicButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnApplyMicrophone, this);
        startButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnStartRecording, this);
        stopButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnStopRecordingOnly, this);
        identifyButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnStopAndIdentify, this);
        addSongButton_->Bind(wxEVT_BUTTON, &SongIdentifierFrame::OnStopAndAddSong, this);
        Bind(wxEVT_TIMER, &SongIdentifierFrame::OnRecordingTimer, this);
        Bind(wxEVT_CLOSE_WINDOW, &SongIdentifierFrame::OnCloseWindow, this);

        Layout();
        Centre();
    }

private:
    App app_;
    wxTimer recordingTimer_;
    std::chrono::steady_clock::time_point recordingStartTime_;
    std::vector<MicrophoneRecorder::MicrophoneDevice> microphones_;

    LaunchPanel* launchPanel_;
    AppBackgroundPanel* appPanel_;
    wxChoice* micChoice_;
    wxTextCtrl* titleInput_;
    wxTextCtrl* artistInput_;
    wxTextCtrl* outputLog_;
    wxStaticText* elapsedValue_;
    wxStaticText* lastMatchTitleValue_;
    wxStaticText* lastMatchArtistValue_;
    wxStaticText* lastMatchIdValue_;

    AppButton* startButton_;
    AppButton* stopButton_;
    AppButton* identifyButton_;
    AppButton* addSongButton_;
    AppButton* refreshMicButton_;
    AppButton* applyMicButton_;

    /**
     * @brief Builds the main application interface inside the provided panel
     * 
     * This method creates the microphone controls, song information fields,
     * recording controls, outputlog, and session summary pannel. Then arranges
     * them using sizers so the layout changes with the window size.
     *
     * @param panel Panel that will own the main application controls
     */
    void BuildAppUi(wxPanel* panel) {
        wxBoxSizer* rootSizer = new wxBoxSizer(wxVERTICAL);
        rootSizer->AddStretchSpacer(4);

        wxBoxSizer* contentRow = new wxBoxSizer(wxHORIZONTAL);
        contentRow->AddSpacer(8);

        wxBoxSizer* leftColumn = new wxBoxSizer(wxVERTICAL);

        //Microphone control buttons (Top UI panel)
        wxBoxSizer* micRow = new wxBoxSizer(wxHORIZONTAL);
        micChoice_ = new wxChoice(panel, wxID_ANY);
        refreshMicButton_ = new AppButton(panel, wxID_ANY, "Refresh");
        applyMicButton_ = new AppButton(panel, wxID_ANY, "Use Selected");
        micRow->Add(new wxStaticText(panel, wxID_ANY, "Microphone:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        micRow->Add(micChoice_, 1, wxRIGHT | wxTOP, 2);
        micRow->Add(refreshMicButton_, 0, wxRIGHT, 8);
        micRow->Add(applyMicButton_, 0);
        leftColumn->Add(micRow, 0, wxALL | wxEXPAND, 8);

        //Song metadata fields
        wxStaticBoxSizer* songMetaSizer = new wxStaticBoxSizer(wxVERTICAL, panel, "Song Metadata (for Add)");
        wxBoxSizer* titleRow = new wxBoxSizer(wxHORIZONTAL);
        titleInput_ = new wxTextCtrl(panel, wxID_ANY);
        titleRow->Add(new wxStaticText(panel, wxID_ANY, "Title:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        titleRow->Add(titleInput_, 1);
        songMetaSizer->Add(titleRow, 0, wxALL | wxEXPAND, 6);

        wxBoxSizer* artistRow = new wxBoxSizer(wxHORIZONTAL);
        artistInput_ = new wxTextCtrl(panel, wxID_ANY);
        artistRow->Add(new wxStaticText(panel, wxID_ANY, "Artist:"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        artistRow->Add(artistInput_, 1);
        songMetaSizer->Add(artistRow, 0, wxALL | wxEXPAND, 6);
        leftColumn->Add(songMetaSizer, 0, wxALL | wxEXPAND, 8);

        //Recording/Identifying/Saving buttons/controls
        wxStaticBoxSizer* recordingSizer = new wxStaticBoxSizer(wxHORIZONTAL, panel, "Recording");
        startButton_ = new AppButton(panel, wxID_ANY, "Start Recording");
        stopButton_ = new AppButton(panel, wxID_ANY, "Stop Only");
        identifyButton_ = new AppButton(panel, wxID_ANY, "Stop + Identify");
        addSongButton_ = new AppButton(panel, wxID_ANY, "Stop + Add Song");
        recordingSizer->Add(startButton_, 1, wxALL | wxEXPAND, 6);
        recordingSizer->Add(stopButton_, 1, wxALL | wxEXPAND, 6);
        recordingSizer->Add(identifyButton_, 1, wxALL | wxEXPAND, 6);
        recordingSizer->Add(addSongButton_, 1, wxALL | wxEXPAND, 6);
        leftColumn->Add(recordingSizer, 0, wxALL | wxEXPAND, 8);

        //Output log
        outputLog_ = new wxTextCtrl(
            panel,
            wxID_ANY,
            "",
            wxDefaultPosition,
            wxSize(-1, 120),
            wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH2
        );
        outputLog_->SetMinSize(wxSize(-1, 120));
        outputLog_->SetMaxSize(wxSize(-1, 120));
        wxBoxSizer* lowerRow = new wxBoxSizer(wxHORIZONTAL);
        lowerRow->Add(outputLog_, 1, wxRIGHT | wxEXPAND, 8);

        //Current session state
        wxStaticBoxSizer* sessionSizer = new wxStaticBoxSizer(wxVERTICAL, panel, "Session");
        elapsedValue_ = new wxStaticText(panel, wxID_ANY, "00:00");
        lastMatchTitleValue_ = new wxStaticText(panel, wxID_ANY, "No last match.");
        lastMatchArtistValue_ = new wxStaticText(panel, wxID_ANY, "");
        lastMatchIdValue_ = new wxStaticText(panel, wxID_ANY, "");

        sessionSizer->Add(new wxStaticText(panel, wxID_ANY, "Elapsed Recording Time:"), 0, wxBOTTOM, 2);
        sessionSizer->Add(elapsedValue_, 0, wxBOTTOM, 8);
        sessionSizer->Add(new wxStaticText(panel, wxID_ANY, "Last Match:"), 0, wxBOTTOM, 2);
        sessionSizer->Add(lastMatchTitleValue_, 0, wxBOTTOM, 4);
        sessionSizer->Add(lastMatchArtistValue_, 0, wxBOTTOM, 2);
        sessionSizer->Add(lastMatchIdValue_, 0);

        lowerRow->Add(sessionSizer, 1, wxLEFT | wxEXPAND, 8);
        leftColumn->Add(lowerRow, 1, wxALL | wxEXPAND, 8);

        contentRow->Add(leftColumn, 20, wxEXPAND);
        contentRow->AddSpacer(8);
        rootSizer->Add(contentRow, 10, wxEXPAND);
        rootSizer->AddStretchSpacer(1);

        panel->SetSizer(rootSizer);
        UpdateRecordingControls(false);
        ResetElapsedRecordingTime();
        ClearLastMatch();
    }

    /**
     * @brief Initializes the application UI after the user leaves the launch screen
     *
     * This method refreshes the microphone list, attempts to initialize
     * the underlying app controller, and reports outcome into the log
     */
    void InitializeAppUi() {
        RefreshMicrophones();

        if (app_.initialize()) {
            AppendLog("Initialized successfully.");
        } else {
            AppendLog("Initialization warning: " + app_.getLastError());
        }
    }

    /**
     * @brief Appends a message to the on-screen output log
     * 
     * Convert incoming messages to a wxString and write it as a new line
     * in the read-only output log.
     *
     * @param message Message text to append to the log
     */
    void AppendLog(const std::string& message) {
        outputLog_->AppendText(wxString::FromUTF8(message) + "\n");
    }

    /**
     * @brief Enables and disables recording-related controls based on recording state
     * 
     * When recording starts, controls that should not change mid recording are
     * disabled. When recording stops, controls are enabled.
     *
     * @param isRecording True if recording is currently active; false otherwise
     */
    void UpdateRecordingControls(bool isRecording) {
        startButton_->Enable(!isRecording);
        stopButton_->Enable(isRecording);
        identifyButton_->Enable(isRecording);
        addSongButton_->Enable(isRecording);
        refreshMicButton_->Enable(!isRecording);
        applyMicButton_->Enable(!isRecording);
        micChoice_->Enable(!isRecording);
    }

    /**
     * @brief Resets the elapsed recording time display to zero
     * 
     * This is used when the application first opens and after a 
     * recording has ended so the session state reflects an idle state.
     */
    void ResetElapsedRecordingTime() {
        elapsedValue_->SetLabel("00:00");
    }

    /**
     * @brief Starts the timer used to update the elapsed recording time display.
     * 
     * The current time stamp is stored as the start time, the xwWidgets timer
     * is started and the elapsed portion of the sesssion state is refreshed
     * immediately.
     */
    void StartRecordingClock() {
        recordingStartTime_ = std::chrono::steady_clock::now();
        recordingTimer_.Start(250);
        UpdateElapsedRecordingTime();
    }

    /**
     * @brief Stops the recording timer and clears the elapsed time display.
     *
     * This is called whenever recording ends, regardless of whether the user
     * stopped recording, identified a song, or added a song to the database.
     */
    void StopRecordingClock() {
        recordingTimer_.Stop();
        ResetElapsedRecordingTime();
    }

    /**
     * @brief Recomputes and displays the elapsed recording time.
     *
     * The current time is compared against the stored recording start time and
     * formatted as minutes and seconds for the session panel.
     */
    void UpdateElapsedRecordingTime() {
        const auto elapsed = std::chrono::steady_clock::now() - recordingStartTime_;
        const auto elapsedSeconds = std::chrono::duration_cast<std::chrono::seconds>(elapsed).count();
        const long minutes = static_cast<long>(elapsedSeconds / 60);
        const long seconds = static_cast<long>(elapsedSeconds % 60);
        elapsedValue_->SetLabel(wxString::Format("%02ld:%02ld", minutes, seconds));
    }

    /**
     * @brief Clears the last-match display for the current GUI session
     *
     * This resets the session panel to indicate that no song has yet been
     * identified during the current session on the application
     */
    void ClearLastMatch() {
        lastMatchTitleValue_->SetLabel("No last match.");
        lastMatchArtistValue_->SetLabel("");
        lastMatchIdValue_->SetLabel("");
    }

    /**
     * @brief Updates the session panel with the most recently identified song
     * 
     * The displayed title, artist, and database song ID are replaced with the
     * metadata of the successful match so the user can see the latest result
     * without having to scroll through the log.
     *
     * @param song Song metadata for the latest successful identification
     */
    void SetLastMatch(const Song& song) {
        lastMatchTitleValue_->SetLabel(wxString::FromUTF8("🎶🎶🎶: " + song.getTitle()));
        lastMatchArtistValue_->SetLabel(wxString::FromUTF8("🎤: " + song.getArtist()));
        lastMatchIdValue_->SetLabel(wxString::Format("Song ID: %d", song.getID()));
    }

    /**
     * @brief Applies the microphone currently selected in the choice control
     * 
     * The selected microphone in the UI is mapped back to the device index
     * and passed to the app controller.
     *
     * @return True if a valid microphone was selected and applied; false otherwise
     */
    bool ApplySelectedMicrophone() {
        const int selection = micChoice_->GetSelection();
        if (selection == wxNOT_FOUND ||
            selection < 0 ||
            selection >= static_cast<int>(microphones_.size())) {
            AppendLog("Please select a microphone.");
            return false;
        }

        const int deviceIndex = microphones_[selection].deviceIndex;
        if (!app_.selectMicrophone(deviceIndex)) {
            AppendLog("Error selecting microphone: " + app_.getLastError());
            return false;
        }

        AppendLog("Using microphone: " + std::string(app_.getSelectedMicrophoneName()));
        return true;
    }

    /**
     * @brief Refreshes the list of available microphones shown in the GUI.
     * 
     * The microphone choice control is refreshed from the App controller,
     * the default device is selected when available, the selected microphone
     * is immediately applied.
     */
    void RefreshMicrophones() {
        microphones_ = app_.listAvailableMicrophones();
        micChoice_->Clear();

        if (microphones_.empty()) {
            AppendLog("Microphone list error: " + app_.getLastError());
            return;
        }

        int defaultSelection = 0;
        for (std::size_t index = 0; index < microphones_.size(); ++index) {
            std::string name = microphones_[index].name;
            if (microphones_[index].isDefault) {
                name += " (system default)";
                defaultSelection = static_cast<int>(index);
            }
            micChoice_->Append(wxString::FromUTF8(name));
        }

        micChoice_->SetSelection(defaultSelection);
        ApplySelectedMicrophone();
    }

    /**
     * @brief Switches from the launch screen to the main application interface
     * 
     * The launcch panel is hidden, the main application is shown, and the actual
     * appliccation UI is initialized before the frame is laid out again.
     *
     * @param event Button click event generated by the launch button
     */
    void OnEnterApp(wxCommandEvent&) {
        launchPanel_->Hide();
        appPanel_->Show();
        InitializeAppUi();
        Layout();
    }

    /**
     * @brief Handles requests to refresh the microphone list.
     *
     * @param event Button click event generated by the refresh button.
     */
    void OnRefreshMicrophones(wxCommandEvent&) {
        RefreshMicrophones();
    }

    /**
     * @brief Handles requests to apply the currently selected microphone.
     *
     * @param event Button click event generated by the apply-microphone button.
     */
    void OnApplyMicrophone(wxCommandEvent&) {
        ApplySelectedMicrophone();
    }

    /**
     * @brief Starts microphone recording from the GUI
     * 
     * The selected microphone is applied, the App controller is asked
     * to begin recording, and the session timer and states are updated on
     * success.
     *
     * @param event Button click event generated by the "Start Recording" button
     */
    void OnStartRecording(wxCommandEvent&) {
        if (!ApplySelectedMicrophone()) {
            return;
        }

        if (!app_.startRecording()) {
            AppendLog("Error: " + app_.getLastError());
            return;
        }

        StartRecordingClock();
        AppendLog("Recording started...");
        UpdateRecordingControls(true);
    }

    /**
     * @brief Stops recording without performing identification or song insertion
     * 
     * The app controller is asked to stop recording, then the elapsed timer,
     * log, and button states are updated to show the idle state.
     *
     * @param event Button click event generated by the "Stop Only" button
     */
    void OnStopRecordingOnly(wxCommandEvent&) {
        if (!app_.stopRecording()) {
            AppendLog("Error: " + app_.getLastError());
            return;
        }

        StopRecordingClock();
        AppendLog("Recording stopped.");
        UpdateRecordingControls(false);
    }

    /**
     * @brief Stops recording and attempts to identify the captured audio
     * 
     * When successful, the session state panel gets updated with the match,
     * and the result is written to the output log. On failure, the error is
     * logged and the recording state is reset.
     *
     * @param event Button click event generated by the identify button
     */
    void OnStopAndIdentify(wxCommandEvent&) {
        Song matchedSong(-1, "", "");
        if (!app_.stopRecordingAndIdentify(matchedSong)) {
            StopRecordingClock();
            AppendLog("Error: " + app_.getLastError());
            UpdateRecordingControls(false);
            return;
        }

        StopRecordingClock();
        SetLastMatch(matchedSong);
        AppendLog("Match found:");
        AppendLog("  Title 🎶: " + matchedSong.getTitle());
        AppendLog("  Artist 🎤: " + matchedSong.getArtist());
        AppendLog("  Song ID: " + std::to_string(matchedSong.getID()));
        UpdateRecordingControls(false);
    }

    /**
     * @brief Stops recording and attempts to add the captured audio as a new song
     * 
     * The title and artist the user entered are validated before the App controller
     * is asked to fingerrprint and store the captured audio in the database.
     *
     * @param event Button click event generated by the add-song button
     */
    void OnStopAndAddSong(wxCommandEvent&) {
        const std::string title = titleInput_->GetValue().ToStdString();
        const std::string artist = artistInput_->GetValue().ToStdString();

        if (title.empty() || artist.empty()) {
            AppendLog("Error: Please enter both title and artist.");
            return;
        }

        if (!app_.stopRecordingAndAddSong(title, artist)) {
            StopRecordingClock();
            AppendLog("Error: " + app_.getLastError());
            UpdateRecordingControls(false);
            return;
        }

        StopRecordingClock();
        AppendLog("Song added to database: " + title + " - " + artist);
        UpdateRecordingControls(false);
    }

    /**
     * @brief Handles timer ticks used to refresh the elapsed recording display.
     *
     * @param event Timer event emitted by the wxWidgets recording timer.
     */
    void OnRecordingTimer(wxTimerEvent&) {
        UpdateElapsedRecordingTime();
    }

    /**
     * @brief Shuts down the application controller when the frame is closing.
     *
     * The recording timer is stopped, the App controller is shut down, and the
     * close event is allowed to continue.
     *
     * @param event Window-close event emitted by wxWidgets.
     */
    void OnCloseWindow(wxCloseEvent& event) {
        recordingTimer_.Stop();
        app_.shutdown();
        event.Skip();
    }
};

/**
 * @class SongIdentifierGuiApp
 * @brief Provides the wxWidgets application entry point for the GUI
 *
 * This class initializes wxWidgets image handlers and creates the main frame
 * for the song identifier application when the GUI starts.
 */
class SongIdentifierGuiApp : public wxApp {
public:
    /**
     * @brief Initializes the GUI application and shows the main frame
     *
     * The method registers image handlers required by the interface, creates
     * the main frame, and makes it visible.
     *
     * @return True if initialization succeeds and the event loop should start
     */
    bool OnInit() override {
        wxInitAllImageHandlers();

        SongIdentifierFrame* frame = new SongIdentifierFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(SongIdentifierGuiApp);
