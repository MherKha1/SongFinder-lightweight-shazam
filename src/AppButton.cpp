/**
 * @file AppButton.cpp
 * @brief Implements custom button behaviour for the application UI.
 * @version 1.1
 * @author Sachin Singh
 */

#include "AppButton.h"

#include <wx/dcbuffer.h>

/**
 * @brief Constructs a custom button and binds its input handlers
 * 
 * Constructs the control for owner drawn painting, applies the label and style,
 * adjusts the font, and connects the mouse, keyboard, focus, and paint events
 * used.
 *
 * @param parent Parent window that owns the control
 * @param id Window identifier for the control
 * @param label Text displayed on the button
 * @param baseColour Default background colour when idle
 */
AppButton::AppButton(wxWindow* parent,
                     wxWindowID id,
                     const wxString& label,
                     const wxColour& baseColour)
    : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE | wxWANTS_CHARS),
      label_(label),
      baseColour_(baseColour),
      hoverColour_(*wxWHITE),
      pressedColour_(wxColour(255, 255, 224)),
      borderColour_(wxColour(70, 70, 70)),
      textColour_(wxColour("#FFD700")),
      hoverTextColour_(*wxBLACK),
      hovering_(false),
      pressed_(false),
      focused_(false) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetLabel(label_);

    wxFont buttonFont = GetFont();
    buttonFont.SetPointSize(buttonFont.GetPointSize() + 1);
    buttonFont.SetWeight(wxFONTWEIGHT_BOLD);
    SetFont(buttonFont);

    Bind(wxEVT_PAINT, &AppButton::OnPaint, this);
    Bind(wxEVT_ENTER_WINDOW, &AppButton::OnMouseEnter, this);
    Bind(wxEVT_LEAVE_WINDOW, &AppButton::OnMouseLeave, this);
    Bind(wxEVT_LEFT_DOWN, &AppButton::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &AppButton::OnLeftUp, this);
    Bind(wxEVT_KEY_DOWN, &AppButton::OnKeyDown, this);
    Bind(wxEVT_KEY_UP, &AppButton::OnKeyUp, this);
    Bind(wxEVT_SET_FOCUS, &AppButton::OnFocus, this);
    Bind(wxEVT_KILL_FOCUS, &AppButton::OnKillFocus, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &AppButton::OnMouseCaptureLost, this);
}

/**
 * @brief Calculates the preferred size of the button from its label dimensions
 * 
 * Measures the label using the font and adds both vertical and horizontal padding
 * so that the it can be sized appropriately.
 *
 * @return Best fit size for the button
 */
wxSize AppButton::DoGetBestSize() const {
    int textWidth = 0;
    int textHeight = 0;

    wxClientDC dc(const_cast<AppButton*>(this));
    dc.SetFont(GetFont());
    dc.GetTextExtent(label_, &textWidth, &textHeight);

    return wxSize(textWidth + 32, textHeight + 20);
}

/**
 * @brief Returns the background colour for the current interaction state
 *
 * The pressed colour takes priority over the hover colour so the button can
 * clearly reflect a click in progress before falling back to its base colour
 *
 * @return Idle, hover, or pressed background colour
 */
wxColour AppButton::CurrentBackground() const {
    if (pressed_) {
        return pressedColour_;
    }

    if (hovering_) {
        return hoverColour_;
    }

    return baseColour_;
}

/**
 * @brief Returns the text colour for the current interaction state
 * 
 * Hovering swaps the label to an alternate text colour for contrast with the
 * white background on hover. While idle and pressed states keep the default
 * label colour.
 *
 * @return Text colour used when painting the label
 */
wxColour AppButton::CurrentTextColour() const {
    if (hovering_ && !pressed_) {
        return hoverTextColour_;
    }

    return textColour_;
}

/**
 * @brief Paints the button border, fill, focus outline, and centered label
 * 
 * The button is rendered. The handler fills the rectangle, an optional dotted
 * focus outine, measurers the label, and centers the text within the bounds.
 *
 * @param event Paint event raised by wxWidgets
 */
void AppButton::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    dc.Clear();

    wxRect rect = GetClientRect();
    if (rect.width <= 0 || rect.height <= 0) {
        return;
    }

    dc.SetPen(wxPen(borderColour_, 2));
    dc.SetBrush(wxBrush(CurrentBackground()));
    dc.DrawRectangle(rect);

    if (focused_) {
        wxRect focusRect = rect.Deflate(3);
        dc.SetPen(wxPen(wxColour(30, 30, 30), 1, wxPENSTYLE_DOT));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(focusRect);
    }

    dc.SetTextForeground(CurrentTextColour());
    dc.SetFont(GetFont());

    int textWidth = 0;
    int textHeight = 0;
    dc.GetTextExtent(label_, &textWidth, &textHeight);

    const int textX = (rect.width - textWidth) / 2;
    const int textY = (rect.height - textHeight) / 2;
    dc.DrawText(label_, textX, textY);
}

/**
 * @brief Refreshes the control after a state change affects its appearance
 *
 * Calling Refresh schedules a repaint so user interactions immediately update
 * the buttons custom drawn visuals
 */
void AppButton::UpdateBackground() {
    Refresh();
}

/**
 * @brief Marks the button as hovered when the cursor enters the control
 *
 * @param event Mouse event raised when the cursor enters the control
 */
void AppButton::OnMouseEnter(wxMouseEvent& event) {
    hovering_ = true;
    UpdateBackground();
    event.Skip();
}

/**
 * @brief Clears hover state when the cursor leaves the control
 *
 * @param event Mouse event raised when the cursor leaves the control
 */
void AppButton::OnMouseLeave(wxMouseEvent& event) {
    hovering_ = false;
    if (!HasCapture()) {
        pressed_ = false;
    }
    UpdateBackground();
    event.Skip();
}

/**
 * @brief Marks the button as pressed and captures the mouse
 *
 * @param event Mouse event raised when the left button is pressed
 */
void AppButton::OnLeftDown(wxMouseEvent& event) {
    pressed_ = true;
    SetFocus();

    if (!HasCapture()) {
        CaptureMouse();
    }
    UpdateBackground();
    event.Skip();
}

/**
 * @brief Releases the pressed state and emits a button event when clicked
 * 
 * @param event Mouse event raised when the left button is released
 */
void AppButton::OnLeftUp(wxMouseEvent& event) {
    const bool wasPressed = pressed_;

    pressed_ = false;
    if (HasCapture()) {
        ReleaseMouse();
    }

    hovering_ = false;
    UpdateBackground();

    if (wasPressed && GetClientRect().Contains(event.GetPosition()) && IsEnabled()) {
        wxCommandEvent clickEvent(wxEVT_BUTTON, GetId());
        clickEvent.SetEventObject(this);
        ProcessWindowEvent(clickEvent);
    }

    event.Skip();
}

/**
 * @brief Handles keyboard press activation for the space and enter keys
 *
 * @param event Key event raised when a key is pressed
 */
void AppButton::OnKeyDown(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_SPACE || event.GetKeyCode() == WXK_RETURN) {
        pressed_ = true;
        UpdateBackground();
        return;
    }

    event.Skip();
}

/**
 * @brief Releases keyboard activation and produces a button event
 *
 * @param event Key event raised when a key is released
 */
void AppButton::OnKeyUp(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_SPACE || event.GetKeyCode() == WXK_RETURN) {
        const bool wasPressed = pressed_;
        pressed_ = false;
        UpdateBackground();

        if (wasPressed && IsEnabled()) {
            wxCommandEvent clickEvent(wxEVT_BUTTON, GetId());
            clickEvent.SetEventObject(this);
            ProcessWindowEvent(clickEvent);
        }
        return;
    }

    event.Skip();
}

/**
 * @brief Records focus and refreshes the button visuals
 *
 * @param event Focus event raised when the control gains focus
 */
void AppButton::OnFocus(wxFocusEvent& event) {
    focused_ = true;
    UpdateBackground();
    event.Skip();
}

/**
 * @brief Clears focus and pressed state when the control loses focus
 *
 * @param event Focus event raised when the control loses focus
 */
void AppButton::OnKillFocus(wxFocusEvent& event) {
    focused_ = false;
    pressed_ = false;
    UpdateBackground();
    event.Skip();
}

/**
 * @brief Resets the pressed state if mouse capture is lost unexpectedly
 *
 * @param event Mouse capture lost event raised by wxWidgets
 */
void AppButton::OnMouseCaptureLost(wxMouseCaptureLostEvent&) {
    pressed_ = false;
    UpdateBackground();
}
