/*
 * Copyright (C) 2011-2026 MicroSIP (http://www.microsip.org)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "stdafx.h"
#include "ButtonEx.h"   
#include "wap/WAPhoneTheme.h" // WAPHONE

 // CButtonEx   
IMPLEMENT_DYNAMIC(CButtonEx, CMFCButton)
CButtonEx::CButtonEx()
{
    m_nFlatStyle = CMFCButton::BUTTONSTYLE_NOBORDERS;
    m_bTransparent = false;
    m_bDrawFocus = FALSE;
    m_FaceColor = WAPhoneTheme::Accent();
    m_TextColor = WAPhoneTheme::AccentText();
}

CButtonEx::~CButtonEx()
{
}

BEGIN_MESSAGE_MAP(CButtonEx, CMFCButton)
    //{{AFX_MSG_MAP(CButtonEx)
    ON_WM_MOUSEMOVE()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CButtonEx::OnMouseMove(UINT nFlags, CPoint point)
{
    CButton::OnMouseMove(nFlags, point);
}

BOOL CButtonEx::EnableWindow(BOOL bEnable)
{
    if (bEnable) {
        m_FaceColor = WAPhoneTheme::Accent();
        m_TextColor = WAPhoneTheme::AccentText();
        SetTextColor(m_TextColor);
        SetFaceColor(m_FaceColor, FALSE);
        Invalidate();
    }
    else {
        SetTextColor(WAPhoneTheme::DisabledText());
        SetFaceColor(WAPhoneTheme::DisabledSurface(), FALSE);
        Invalidate();
    }
    return CMFCButton::EnableWindow(bEnable);
}
