/**
 * @file AppButton.h
 * @brief Declares a custom wxWidgets button control with hover, press, and focus states.
 * @version 1.1
 * @author Sachin Singh
 */

#pragma once

#include <wx/colour.h>
#include <wx/control.h>
#include <wx/string.h>



/**
 * @brief Custom button control used by the application UI
 *
 * Constructs the control for owner drawn painting, applies the label and style,
 * adjusts the font, and connects the mouse, keyboard, focus, and paint events
 * used.
 */
class AppButton : public wxControl {
public:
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
    AppButton(wxWindow* parent,
              wxWindowID id,
              const wxString& label,
              const wxColour& baseColour = wxColour(92, 149, 209));

private:
    wxString label_;
    wxColour baseColour_;
    wxColour hoverColour_;
    wxColour pressedColour_;
    wxColour borderColour_;
    wxColour textColour_;
    wxColour hoverTextColour_;
    bool hovering_;
    bool pressed_;
    bool focused_;

    /**
     * @brief Calculates the preferred size of the button from its label dimensions
     *
     * Measures the label using the font and adds both vertical and horizontal padding
     * so that the it can be sized appropriately.
     *
     * @return Best fit size for the button
     */
    wxSize DoGetBestSize() const override;

    /**
     * @brief Returns the background colour for the current interaction state
     *
     * The pressed colour takes priority over the hover colour so the button can
     * clearly reflect a click in progress before falling back to its base colour
     *
     * @return Idle, hover, or pressed background colour
     */
    wxColour CurrentBackground() const;

    /**
     * @brief Returns the text colour for the current interaction state
     *
     * Hovering swaps the label to an alternate text colour for contrast with the
     * white background on hover. While idle and pressed states keep the default
     * label colour.
     *
     * @return Text colour used when painting the label
     */
    wxColour CurrentTextColour() const;

    /**
     * @brief Refreshes the control after a state change affects its appearance
     *
     * Calling Refresh schedules a repaint so user interactions immediately update
     * the buttons custom drawn visuals
     */
    void UpdateBackground();

    /**
     * @brief Paints the button border, fill, focus outline, and centered label
     *
     * The button is rendered. The handler fills the rectangle, an optional dotted
     * focus outine, measurers the label, and centers the text within the bounds.
     *
     * @param event Paint event raised by wxWidgets
     */
    void OnPaint(wxPaintEvent& event);

    /**
     * @brief Marks the button as hovered when the cursor enters the control
     *
     * @param event Mouse event raised when the cursor enters the control
     */
    void OnMouseEnter(wxMouseEvent& event);

    /**
     * @brief Clears hover state when the cursor leaves the control
     *
     * @param event Mouse event raised when the cursor leaves the control
     */
    void OnMouseLeave(wxMouseEvent& event);

    /**
     * @brief Marks the button as pressed and captures the mouse
     *
     * @param event Mouse event raised when the left button is pressed
     */
    void OnLeftDown(wxMouseEvent& event);

    /**
     * @brief Releases the pressed state and emits a button event when clicked
     *
     * @param event Mouse event raised when the left button is released
     */
    void OnLeftUp(wxMouseEvent& event);

    /**
     * @brief Handles keyboard press activation for the space and enter keys
     *
     * @param event Key event raised when a key is pressed
     */
    void OnKeyDown(wxKeyEvent& event);

    /**
     * @brief Releases keyboard activation and produces a button event
     *
     * @param event Key event raised when a key is released
     */
    void OnKeyUp(wxKeyEvent& event);

    /**
     * @brief Records focus and refreshes the button visuals
     *
     * @param event Focus event raised when the control gains focus
     */
    void OnFocus(wxFocusEvent& event);

    /**
     * @brief Clears focus and pressed state when the control loses focus
     *
     * @param event Focus event raised when the control loses focus
     */
    void OnKillFocus(wxFocusEvent& event);

    /**
     * @brief Resets the pressed state if mouse capture is lost unexpectedly
     *
     * @param event Mouse capture lost event raised by wxWidgets
     */
    void OnMouseCaptureLost(wxMouseCaptureLostEvent& event);
};
