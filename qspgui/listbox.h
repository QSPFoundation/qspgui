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

#ifndef LISTBOX_H
    #define LISTBOX_H

    #include <wx/wx.h>
    #include <wx/vlbox.h>
    #include <vector>
    #include "lite/lite_container.h"
    #include "pathprovider.h"

    enum ListBoxType
    {
        LB_NORMAL,
        LB_EXTENDED
    };

    // Every item is a small litehtml document
    class QSPListBox : public wxVListBox, private QSPLiteHost
    {
    public:
        // C-tors / D-tor
        QSPListBox(wxWindow *parent, wxWindowID id, ListBoxType type = LB_NORMAL);
        ~QSPListBox() override;

        // Methods
        void RefreshUI();
        void BeginItems();
        void AddItem(const wxString& image, const wxString& desc);
        void EndItems();
        void SetPathProvider(PathProvider *provider);

        // Accessors
        void SetIsHtml(bool isHtml);
        void SetToShowNums(bool toShow);
        void SetTextFont(const wxFont& font);
        wxFont GetTextFont() const { return m_font; }
        void SetLinkColor(const wxColour& clr);
        const wxColour& GetLinkColor() const { return m_linkColor; }
    protected:
        // The document is rebuilt when the selection changes, the colors depend on it
        struct Item
        {
            litehtml::document::ptr document;
            bool isSelected;
        };

        // QSPLiteHost
        void OnLinkClicked(const wxString& WXUNUSED(href)) override {}
        void OnCursorChanged(bool WXUNUSED(isLink)) override {}
        litehtml::position GetViewport() const override;

        // Internal methods
        void OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const override;
        wxCoord OnMeasureItem(size_t n) const override;
        double GetScale() const;
        float GetLayoutWidth() const;
        litehtml::document *GetDocument(size_t n, bool isSelected) const;
        wxString GetItemHtml(size_t n) const;
        void ResetItems();

        // Events
        void OnMouseMove(wxMouseEvent& event);
        void OnMouseClick(wxMouseEvent& event);
        void OnChar(wxKeyEvent& event);
        void OnKeyUp(wxKeyEvent& event);
        void OnMouseWheel(wxMouseEvent& event);
        void OnSize(wxSizeEvent& event);
        void OnDPIChanged(wxDPIChangedEvent& event);
        void OnAnimationTimer(wxTimerEvent& event);

        // Fields
        mutable QSPLiteContainer m_container;
        mutable std::vector<Item> m_items;
        wxTimer m_animationTimer;
        int m_layoutWidth;
        PathProvider *m_pathProvider;
        ListBoxType m_type;
        bool m_toUseHtml;
        bool m_toShowNums;
        wxFont m_font;
        wxColour m_linkColor;
        wxArrayString m_images;
        wxArrayString m_descs;
        wxArrayString m_newImages;
        wxArrayString m_newDescs;
    };

#endif
