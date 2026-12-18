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

#include "listbox.h"
#include "comtools.h"
#include <wx/wupdlock.h>
#include <algorithm>
#include <cmath>

namespace
{
    const int ANIMATION_TICK_MS = 20;
}

QSPListBox::QSPListBox(wxWindow *parent, wxWindowID id, ListBoxType type) :
    wxVListBox(parent, id, wxDefaultPosition, wxDefaultSize, wxNO_BORDER),
    m_container(*this)
{
    m_layoutWidth = -1;
    m_pathProvider = NULL;
    m_type = type;
    m_toUseHtml = false;
    m_toShowNums = false;
    m_font = *wxNORMAL_FONT;
    m_linkColor = wxColour(0, 0, 0xFF);
    m_animationTimer.SetOwner(this);
    SetSelectionBackground(wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT));

    Bind(wxEVT_MOTION, &QSPListBox::OnMouseMove, this);
    Bind(wxEVT_LEFT_DOWN, &QSPListBox::OnMouseClick, this);
    Bind(wxEVT_CHAR, &QSPListBox::OnChar, this);
    Bind(wxEVT_KEY_UP, &QSPListBox::OnKeyUp, this);
    Bind(wxEVT_MOUSEWHEEL, &QSPListBox::OnMouseWheel, this);
    Bind(wxEVT_SIZE, &QSPListBox::OnSize, this);
    Bind(wxEVT_DPI_CHANGED, &QSPListBox::OnDPIChanged, this);
    Bind(wxEVT_TIMER, &QSPListBox::OnAnimationTimer, this);

    ResetItems();
}

QSPListBox::~QSPListBox()
{
    m_animationTimer.Stop();
    m_items.clear();
}

void QSPListBox::SetPathProvider(PathProvider *provider)
{
    m_pathProvider = provider;
    m_container.SetPathProvider(provider);
}

double QSPListBox::GetScale() const
{
    return QSPLiteContainer::GetScale(*this);
}

float QSPListBox::GetLayoutWidth() const
{
    return static_cast<float>(std::max(GetClientSize().x, 1) / GetScale());
}

litehtml::position QSPListBox::GetViewport() const
{
    return litehtml::position(0.0f, 0.0f, GetLayoutWidth(), static_cast<float>(GetClientSize().y / GetScale()));
}

void QSPListBox::ResetItems()
{
    m_items.clear();
    m_container.SetDefaultFont(m_font.GetFaceName(), QSPLiteContainer::GetFontSizeInPixels(*this, m_font, GetScale()));
}

void QSPListBox::RefreshUI()
{
    wxWindowUpdateLocker locker(this);
    ResetItems();
    SetItemCount(GetItemCount());
    RefreshAll();
}

void QSPListBox::BeginItems()
{
    m_newImages.Clear();
    m_newDescs.Clear();
}

void QSPListBox::AddItem(const wxString& image, const wxString& desc)
{
    m_newImages.Add(image);
    m_newDescs.Add(desc);
}

void QSPListBox::EndItems()
{
    size_t count;
    if (m_images != m_newImages || m_descs != m_newDescs)
    {
        m_images = m_newImages;
        m_descs = m_newDescs;
        wxWindowUpdateLocker locker(this);
        ResetItems();
        count = m_descs.GetCount();
        SetItemCount(count);
        RefreshAll();
        if (count) ScrollToRow(0);
    }
}

void QSPListBox::SetIsHtml(bool isHtml)
{
    if (m_toUseHtml != isHtml)
    {
        m_toUseHtml = isHtml;
        RefreshUI();
    }
}

void QSPListBox::SetToShowNums(bool toShow)
{
    if (m_toShowNums != toShow)
    {
        m_toShowNums = toShow;
        RefreshUI();
    }
}

void QSPListBox::SetTextFont(const wxFont& font)
{
    if (!m_font.GetFaceName().IsSameAs(font.GetFaceName(), false) || m_font.GetPointSize() != font.GetPointSize())
    {
        m_font = font;
        RefreshUI();
    }
}

void QSPListBox::SetLinkColor(const wxColour& clr)
{
    m_linkColor = clr;
    RefreshUI();
}

wxString QSPListBox::GetItemHtml(size_t n) const
{
    wxString text(QSPTools::HtmlizeWhitespaces(m_toUseHtml ? m_descs[n] : QSPTools::ProceedAsPlain(m_descs[n])));
    wxString cells;
    if (m_toShowNums && n < 9)
        cells << wxString::Format(wxT("<td>[%d]</td>"), (int)(n + 1));
    if (!m_images[n].IsEmpty())
        cells << wxT("<td class=\"icon\"><img src=\"") << m_images[n] << wxT("\"></td>");
    cells << wxT("<td width=\"100%\">") << text << wxT("</td>");
    return wxT("<table cellspacing=\"4\" cellpadding=\"0\"><tr>") + cells + wxT("</tr></table>");
}

litehtml::document *QSPListBox::GetDocument(size_t n, bool isSelected) const
{
    if (n >= m_descs.GetCount()) return NULL;
    if (m_items.size() != m_descs.GetCount()) m_items.assign(m_descs.GetCount(), Item());

    Item& item = m_items[n];
    if (item.document && item.isSelected != isSelected) item.document.reset();
    if (!item.document)
    {
        item.isSelected = isSelected;
        wxColour color(isSelected ? wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHTTEXT) : GetForegroundColour());
        wxString style(wxString::Format(
            wxT("body{margin:0;color:#%s}")
            wxT("a{color:#%s}")
            wxT("a.plain{text-decoration:none}")
            wxT("td.icon img{display:block}")
            wxT("hr{color:gray}"),
            QSPTools::GetHexColor(color), QSPTools::GetHexColor(isSelected ? color : m_linkColor)));
        item.document = litehtml::document::createFromString(GetItemHtml(n).utf8_string(), &m_container,
            std::string(litehtml::master_css) + style.utf8_string());
        item.document->render(GetLayoutWidth());
    }
    return item.document.get();
}

wxCoord QSPListBox::OnMeasureItem(size_t n) const
{
    const litehtml::document *document = GetDocument(n, IsSelected(n));
    if (!document) return 1;
    return std::max(static_cast<wxCoord>(std::ceil(static_cast<float>(document->height()) * GetScale())), 1);
}

void QSPListBox::OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const
{
    litehtml::document *document = GetDocument(n, IsSelected(n));
    if (!document) return;

    std::unique_ptr<wxGraphicsContext> gc(QSPLiteContainer::GetRenderer()->CreateContextFromUnknownDC(dc));
    if (!gc) return;

    double scale = GetScale();
    gc->Clip(rect.x, rect.y, rect.width, rect.height);
    gc->Translate(rect.x, rect.y);
    gc->Scale(scale, scale);
    litehtml::position clip(0.0f, 0.0f, static_cast<float>(rect.width / scale + 1), static_cast<float>(rect.height / scale + 1));
    document->draw(reinterpret_cast<litehtml::uint_ptr>(gc.get()), 0.0f, 0.0f, &clip);

    if (m_container.HasAnimations() && !m_animationTimer.IsRunning())
        const_cast<wxTimer&>(m_animationTimer).Start(ANIMATION_TICK_MS);
}

void QSPListBox::OnMouseMove(wxMouseEvent& event)
{
    int item;
    event.Skip();
    if (m_type == LB_EXTENDED)
    {
        item = VirtualHitTest(event.GetY());
        if (item != wxNOT_FOUND) DoHandleItemClick(item, 0);
    }
}

void QSPListBox::OnMouseClick(wxMouseEvent& event)
{
    event.Skip();
    event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
    if (m_type == LB_EXTENDED) OnLeftDClick(event);
}

void QSPListBox::OnChar(wxKeyEvent& event)
{
    event.Skip();
    if (m_type == LB_EXTENDED && event.GetKeyCode() == WXK_RETURN && GetSelection() != wxNOT_FOUND)
    {
        wxCommandEvent clickEvent(wxEVT_COMMAND_LISTBOX_DOUBLECLICKED, GetId());
        clickEvent.SetEventObject(this);
        clickEvent.SetInt(GetSelection());
        ProcessEvent(clickEvent);
        SetFocus();
    }
}

void QSPListBox::OnKeyUp(wxKeyEvent& event)
{
    event.Skip();
    event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
}

void QSPListBox::OnMouseWheel(wxMouseEvent& event)
{
    event.Skip();
    if (wxFindWindowAtPoint(wxGetMousePosition()) != this)
        event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
}

void QSPListBox::OnSize(wxSizeEvent& event)
{
    event.Skip();
    int width = GetClientSize().x;
    if (width != m_layoutWidth)
    {
        m_layoutWidth = width;
        m_items.clear();
        SetItemCount(GetItemCount());
        RefreshAll();
    }
}

void QSPListBox::OnDPIChanged(wxDPIChangedEvent& event)
{
    event.Skip();
    RefreshUI();
}

void QSPListBox::OnAnimationTimer(wxTimerEvent& WXUNUSED(event))
{
    if (!m_container.HasAnimations())
        m_animationTimer.Stop();
    else if (m_container.AdvanceAnimations())
        Refresh();
}
