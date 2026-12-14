// Copyright (C) 2001-2025 Val Argunov (byte AT qsp DOT org)
/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

#ifndef TEXTBOX_H
    #define TEXTBOX_H

    #include <wx/wx.h>
    #include <wx/scrolwin.h>
    #include <wx/html/htmlwin.h>
    #include "lite/lite_container.h"
    #include "pathprovider.h"

    // Shows the HTML text with litehtml, links are reported as wxHtmlLinkEvent
    class QSPTextBox : public wxScrolledCanvas, private QSPLiteHost
    {
    public:
        // C-tors / D-tor
        QSPTextBox(wxWindow *parent, wxWindowID id);
        ~QSPTextBox() override;

        // Methods
        void RefreshUI();
        void LoadBackImage(const wxString& imagePath);
        void SetPathProvider(PathProvider *provider);
        void ScrollToAnchor(const wxString& anchor);

        // Accessors
        void SetIsHtml(bool isHtml);
        void SetText(const wxString& text, bool toScroll = false);
        void SetTextFont(const wxFont& font);
        wxFont GetTextFont() const { return m_font; }
        wxString GetText() const { return m_text; }
        void SetLinkColor(const wxColour& clr);
        const wxColour& GetLinkColor() const { return m_linkColor; }
        wxSize GetContentSize() const;

        void ScrollWindow(int dx, int dy, const wxRect *rect = NULL) override;
    protected:
        // QSPLiteHost
        void OnLinkClicked(const wxString& href) override;
        void OnCursorChanged(bool isLink) override;
        litehtml::position GetViewport() const override;

        // Internal methods
        double GetScale() const;
        wxPoint ToDocument(const wxPoint& pos) const;
        void LayoutDocument();
        void CalcImageSize();
        void UpdateAnimationTimer();

        // Events
        void OnPaint(wxPaintEvent& event);
        void OnSize(wxSizeEvent& event);
        void OnMouseMove(wxMouseEvent& event);
        void OnMouseDown(wxMouseEvent& event);
        void OnMouseUp(wxMouseEvent& event);
        void OnMouseLeave(wxMouseEvent& event);
        void OnMouseWheel(wxMouseEvent& event);
        void OnKeyUp(wxKeyEvent& event);
        void OnDPIChanged(wxDPIChangedEvent& event);
        void OnAnimationTimer(wxTimerEvent& event);

        // Fields
        QSPLiteContainer m_container;
        litehtml::document::ptr m_document;
        PathProvider *m_pathProvider;
        bool m_toUseHtml;
        wxString m_imagePath;
        wxFont m_font;
        wxString m_text;
        wxColour m_linkColor;
        int m_layoutWidth;
        wxBitmap m_bmpBg;
        wxBitmap m_bmpRealBg;
        int m_posX;
        int m_posY;
        wxTimer m_animationTimer;
    };

#endif
