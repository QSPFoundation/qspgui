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

#ifndef LINKEVENT_H
    #define LINKEVENT_H

    #include <wx/wx.h>

    class QSPLinkEvent : public wxCommandEvent
    {
    public:
        // C-tors / D-tor
        QSPLinkEvent(wxEventType type = wxEVT_NULL, int id = 0, const wxString& href = wxEmptyString);
        QSPLinkEvent(const QSPLinkEvent& event);

        // Accessors
        const wxString& GetHref() const { return m_href; }

        // Overloaded methods
        wxEvent *Clone() const override
        {
            return new QSPLinkEvent(*this);
        }
    protected:
        // Fields
        wxString m_href;
    private:
        wxDECLARE_DYNAMIC_CLASS_NO_ASSIGN(QSPLinkEvent);
    };

    wxDECLARE_EVENT(wxEVT_QSP_LINK_CLICKED, QSPLinkEvent);

    typedef void (wxEvtHandler::*QSPLinkEventFunction)(QSPLinkEvent&);

    #define QSPLinkEventHandler(func) \
        wxEVENT_HANDLER_CAST(QSPLinkEventFunction, func)

    #define EVT_QSP_LINK_CLICKED(id, func) \
        wx__DECLARE_EVT1(wxEVT_QSP_LINK_CLICKED, id, QSPLinkEventHandler(func))

#endif
