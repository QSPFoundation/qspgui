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

#include "textbox.h"
#include "comtools.h"
#include <wx/dcbuffer.h>
#include <algorithm>
#include <cmath>

namespace
{
    const int ANIMATION_TICK_MS = 20;
    const int PAGE_MARGIN = 5;

    bool HasBox(const litehtml::position& pos)
    {
        return static_cast<float>(pos.width) > 0.0f || static_cast<float>(pos.height) > 0.0f;
    }

    // Empty anchors like <a name="x"></a> have no box, the next box after them is used instead
    bool FindBoxAfter(const litehtml::element::ptr& node, const litehtml::element *target, bool& isPassed, litehtml::position& pos)
    {
        if (isPassed)
        {
            pos = node->get_placement();
            if (HasBox(pos)) return true;
        }
        if (node.get() == target) isPassed = true;
        for (const litehtml::element::ptr& child : node->children())
            if (FindBoxAfter(child, target, isPassed, pos)) return true;
        return false;
    }

    void NoRedraw(const litehtml::position&) {}
}

QSPTextBox::QSPTextBox(wxWindow *parent, wxWindowID id) :
    wxScrolledCanvas(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE | wxFULL_REPAINT_ON_RESIZE),
    m_container(*this)
{
    m_pathProvider = NULL;
    m_toUseHtml = false;
    m_font = *wxNORMAL_FONT;
    m_linkColor = wxColour(0, 0, 0xFF);
    m_layoutWidth = -1;
    m_posX = m_posY = 0;
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetScrollRate(FromDIP(16), FromDIP(16));
    m_animationTimer.SetOwner(this);

    Bind(wxEVT_PAINT, &QSPTextBox::OnPaint, this);
    Bind(wxEVT_SIZE, &QSPTextBox::OnSize, this);
    Bind(wxEVT_MOTION, &QSPTextBox::OnMouseMove, this);
    Bind(wxEVT_LEFT_DOWN, &QSPTextBox::OnMouseDown, this);
    Bind(wxEVT_LEFT_UP, &QSPTextBox::OnMouseUp, this);
    Bind(wxEVT_LEAVE_WINDOW, &QSPTextBox::OnMouseLeave, this);
    Bind(wxEVT_MOUSEWHEEL, &QSPTextBox::OnMouseWheel, this);
    Bind(wxEVT_KEY_UP, &QSPTextBox::OnKeyUp, this);
    Bind(wxEVT_DPI_CHANGED, &QSPTextBox::OnDPIChanged, this);
    Bind(wxEVT_TIMER, &QSPTextBox::OnAnimationTimer, this);

    RefreshUI();
}

QSPTextBox::~QSPTextBox()
{
    m_animationTimer.Stop();
    m_document.reset();
}

double QSPTextBox::GetScale() const
{
    return QSPLiteContainer::GetScale(*this);
}

wxPoint QSPTextBox::ToDocument(const wxPoint& pos) const
{
    wxPoint unscrolled(CalcUnscrolledPosition(pos));
    double scale = GetScale();
    return wxPoint(static_cast<int>(unscrolled.x / scale), static_cast<int>(unscrolled.y / scale));
}

litehtml::position QSPTextBox::GetViewport() const
{
    double scale = GetScale();
    wxPoint origin(CalcUnscrolledPosition(wxPoint(0, 0)));
    wxSize size(GetClientSize());
    return litehtml::position(static_cast<float>(origin.x / scale), static_cast<float>(origin.y / scale),
        static_cast<float>(size.x / scale), static_cast<float>(size.y / scale));
}

void QSPTextBox::SetPathProvider(PathProvider *provider)
{
    m_pathProvider = provider;
    m_container.SetPathProvider(provider);
}

void QSPTextBox::SetIsHtml(bool isHtml)
{
    if (m_toUseHtml != isHtml)
    {
        m_toUseHtml = isHtml;
        RefreshUI();
    }
}

void QSPTextBox::RefreshUI()
{
    m_container.SetDefaultFont(m_font.GetFaceName(), QSPLiteContainer::GetFontSizeInPixels(*this, m_font, GetScale()));

    wxString style(wxString::Format(
        wxT("body{margin:%dpx;color:#%s}")
        wxT("a{color:#%s}")
        wxT("a.plain{text-decoration:none}")
        wxT("th{text-align:center}")
        wxT("hr{color:gray}"),
        PAGE_MARGIN, QSPTools::GetHexColor(GetForegroundColour()), QSPTools::GetHexColor(m_linkColor)));
    wxString text(QSPTools::HtmlizeWhitespaces(m_toUseHtml ? m_text : QSPTools::ProceedAsPlain(m_text)));

    m_document = litehtml::document::createFromString(text.utf8_string(), &m_container,
        std::string(litehtml::master_css) + style.utf8_string());
    m_layoutWidth = -1;
    LayoutDocument();
    UpdateAnimationTimer();
    Refresh();
}

void QSPTextBox::LayoutDocument()
{
    wxSize client(GetClientSize());
    if (!m_document || client.x <= 0 || client.x == m_layoutWidth) return;
    m_layoutWidth = client.x;

    double scale = GetScale();
    m_document->media_changed();
    m_document->render(static_cast<float>(client.x / scale));
    int width = static_cast<int>(std::ceil(static_cast<float>(m_document->width()) * scale));
    int height = static_cast<int>(std::ceil(static_cast<float>(m_document->height()) * scale));
    SetVirtualSize(std::max(width, client.x), height);
}

void QSPTextBox::LoadBackImage(const wxString& imagePath)
{
    if (m_imagePath != imagePath)
    {
        m_imagePath = imagePath;
        m_bmpBg = wxNullBitmap;
        wxString fullImagePath(m_pathProvider ? m_pathProvider->ComposeGamePath(imagePath) : imagePath);
        if (wxFileExists(fullImagePath))
        {
            wxImage image;
            if (image.LoadFile(fullImagePath))
                m_bmpBg = wxBitmap(image);
        }
        CalcImageSize();
        Refresh();
    }
}

void QSPTextBox::CalcImageSize()
{
    m_bmpRealBg = wxNullBitmap;
    if (m_bmpBg.IsOk())
    {
        int w, h;
        GetClientSize(&w, &h);
        if (w < 1) w = 1;
        if (h < 1) h = 1;
        int srcW = m_bmpBg.GetWidth(), srcH = m_bmpBg.GetHeight();
        int destW = srcW * h / srcH, destH = srcH * w / srcW;
        if (destW > w)
            destW = w;
        else
            destH = h;
        m_posX = (w - destW) / 2;
        m_posY = (h - destH) / 2;
        if (destW > 0 && destH > 0)
            m_bmpRealBg = wxBitmap(m_bmpBg.ConvertToImage().Scale(destW, destH));
    }
}

void QSPTextBox::SetText(const wxString& text, bool toScroll)
{
    if (m_text != text)
    {
        if (toScroll)
        {
            if (m_text.IsEmpty() || !text.StartsWith(m_text))
                toScroll = false;
        }
        m_text = text;
        RefreshUI();
        Scroll(0, toScroll ? GetVirtualSize().y : 0);
    }
}

void QSPTextBox::SetTextFont(const wxFont& font)
{
    if (!m_font.GetFaceName().IsSameAs(font.GetFaceName(), false) || m_font.GetPointSize() != font.GetPointSize())
    {
        m_font = font;
        RefreshUI();
    }
}

void QSPTextBox::SetLinkColor(const wxColour& clr)
{
    m_linkColor = clr;
    RefreshUI();
}

wxSize QSPTextBox::GetContentSize() const
{
    if (!m_document) return wxSize();
    double scale = GetScale();
    return wxSize(static_cast<int>(std::ceil(static_cast<float>(m_document->width()) * scale)),
        static_cast<int>(std::ceil(static_cast<float>(m_document->height()) * scale)));
}

void QSPTextBox::ScrollToAnchor(const wxString& anchor)
{
    if (!m_document) return;
    wxString name(anchor.StartsWith(wxT("#")) ? anchor.Mid(1) : anchor);
    if (name.find_first_of(wxT("\"\\")) != wxString::npos) return;

    litehtml::element::ptr element;
    litehtml::element::ptr root(m_document->root());
    if (root && !name.IsEmpty())
    {
        std::string quoted("\"" + name.utf8_string() + "\"");
        element = root->select_one("[id=" + quoted + "]");
        if (!element) element = root->select_one("a[name=" + quoted + "]");
    }

    int unitX, unitY;
    GetScrollPixelsPerUnit(&unitX, &unitY);
    if (unitY <= 0) return;
    if (!element)
    {
        // Like browsers, "#" and "#top" go to the top of the page
        if (name.IsEmpty() || name.IsSameAs(wxT("top"), false)) Scroll(-1, 0);
        return;
    }

    litehtml::position pos(element->get_placement());
    if (!HasBox(pos))
    {
        bool isPassed = false;
        if (!FindBoxAfter(root, element.get(), isPassed, pos)) pos.y = m_document->height();
    }
    Scroll(-1, static_cast<int>(static_cast<float>(pos.y) * GetScale()) / unitY);
}

void QSPTextBox::OnLinkClicked(const wxString& href)
{
    // The handlers may change the text, so the document must not be in use
    CallAfter([this, href] {
        wxMouseEvent mouseEvent(wxEVT_LEFT_UP);
        wxHtmlLinkInfo info(href);
        info.SetEvent(&mouseEvent);
        wxHtmlLinkEvent event(GetId(), info);
        event.SetEventObject(this);
        HandleWindowEvent(event);
    });
}

void QSPTextBox::ScrollWindow(int WXUNUSED(dx), int WXUNUSED(dy), const wxRect *WXUNUSED(rect))
{
    // The background image doesn't scroll, so the whole window is repainted
    Refresh();
}

void QSPTextBox::OnCursorChanged(bool isLink)
{
    SetCursor(isLink ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
}

void QSPTextBox::UpdateAnimationTimer()
{
    if (m_container.HasAnimations())
    {
        if (!m_animationTimer.IsRunning()) m_animationTimer.Start(ANIMATION_TICK_MS);
    }
    else
        m_animationTimer.Stop();
}

void QSPTextBox::OnAnimationTimer(wxTimerEvent& WXUNUSED(event))
{
    if (!m_container.HasAnimations())
        m_animationTimer.Stop();
    else if (m_container.AdvanceAnimations())
        Refresh();
}

void QSPTextBox::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    wxAutoBufferedPaintDC dc(this);
    std::unique_ptr<wxGraphicsContext> gc(QSPLiteContainer::GetRenderer()->CreateContextFromUnknownDC(dc));
    if (!gc) return;

    wxSize size(GetClientSize());
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->SetBrush(wxBrush(GetBackgroundColour()));
    gc->DrawRectangle(0, 0, size.x, size.y);
    if (m_bmpRealBg.IsOk())
        gc->DrawBitmap(m_bmpRealBg, m_posX, m_posY, m_bmpRealBg.GetWidth(), m_bmpRealBg.GetHeight());

    if (!m_document) return;

    double scale = GetScale();
    wxPoint origin(CalcUnscrolledPosition(wxPoint(0, 0)));
    wxRect update(GetUpdateRegion().GetBox());
    gc->Scale(scale, scale);
    litehtml::position clip(static_cast<float>(update.x / scale), static_cast<float>(update.y / scale),
        static_cast<float>(update.width / scale + 1), static_cast<float>(update.height / scale + 1));
    m_document->draw(reinterpret_cast<litehtml::uint_ptr>(gc.get()),
        static_cast<float>(-origin.x / scale), static_cast<float>(-origin.y / scale), &clip);
}

void QSPTextBox::OnSize(wxSizeEvent& event)
{
    event.Skip();
    LayoutDocument();
    CalcImageSize();
    Refresh();
}

void QSPTextBox::OnMouseMove(wxMouseEvent& event)
{
    event.Skip();
    if (!m_document) return;
    wxPoint pos(ToDocument(event.GetPosition()));
    double scale = GetScale();
    if (m_document->on_mouse_over(pos.x, pos.y, static_cast<float>(event.GetX() / scale),
        static_cast<float>(event.GetY() / scale), NoRedraw))
        Refresh();
}

void QSPTextBox::OnMouseDown(wxMouseEvent& event)
{
    event.Skip();
    event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
    SetFocus();
    if (!m_document) return;
    wxPoint pos(ToDocument(event.GetPosition()));
    double scale = GetScale();
    if (m_document->on_lbutton_down(pos.x, pos.y, static_cast<float>(event.GetX() / scale),
        static_cast<float>(event.GetY() / scale), NoRedraw))
        Refresh();
}

void QSPTextBox::OnMouseUp(wxMouseEvent& event)
{
    event.Skip();
    if (!m_document) return;
    wxPoint pos(ToDocument(event.GetPosition()));
    double scale = GetScale();
    if (m_document->on_lbutton_up(pos.x, pos.y, static_cast<float>(event.GetX() / scale),
        static_cast<float>(event.GetY() / scale), NoRedraw))
        Refresh();
}

void QSPTextBox::OnMouseLeave(wxMouseEvent& event)
{
    event.Skip();
    if (m_document && m_document->on_mouse_leave(NoRedraw)) Refresh();
}

void QSPTextBox::OnMouseWheel(wxMouseEvent& event)
{
    event.Skip();
    if (wxFindWindowAtPoint(wxGetMousePosition()) != this)
        event.ResumePropagation(wxEVENT_PROPAGATE_MAX);
}

void QSPTextBox::OnKeyUp(wxKeyEvent& event)
{
    event.Skip();
    wxKeyEvent keyEvent(event);
    keyEvent.ResumePropagation(wxEVENT_PROPAGATE_MAX);
    TryAfter(keyEvent);
}

void QSPTextBox::OnDPIChanged(wxDPIChangedEvent& event)
{
    event.Skip();
    SetScrollRate(FromDIP(16), FromDIP(16));
    RefreshUI();
    CalcImageSize();
}
