//----------------------------------------------------------------------------------------------------------------------
//	CCoreGraphicsRenderer.h			©2020 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

#include "C2DRenderer.h"
#include "CCoreGraphics.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: CCoreGraphicsRenderer

class CCoreGraphicsRenderer : public C2DRenderer {
	// Classes
	private:
		class Internals;

	// Methods
	public:
								// Lifecycle methods
		explicit				CCoreGraphicsRenderer(CBitmap& bitmap);
								CCoreGraphicsRenderer(CGContextRef contextRef, CGFloat height);
								~CCoreGraphicsRenderer();

								// C2DRenderer methods
					void		setFillColor(const CColor& color);
					void		setStrokeColor(const CColor& color);

					void		beginClip(const S2DRectF32& rect);
					void		endClip();

					void		strokeLine(const S2DPointF32& startPoint, const S2DPointF32& endPoint,
										bool antiAlias = true, Float32 lineWidth = 1.0) const;
					void		strokeLines(const TBuffer<S2DPointF32>& points, bool antiAlias = true,
										Float32 lineWidth = 1.0) const;
					void		strokeLineSegments(const TBuffer<S2DPointF32>& points, bool antiAlias = true,
										Float32 lineWidth = 1.0) const;

					void		fillRect(const S2DRectF32& rect) const;
					void		shadeRect(const S2DRectF32& rect, const S2DPointF32& shadeStartPoint,
										const S2DPointF32& shadeEndPoint, const CColor& startColor,
										const CColor& endColor) const;
					void		strokeRect(const S2DRectF32& rect) const;

					void		strokePath(const S2DPath32& path, Float32 lineWidth = 1.0,
										const S2DAffineTransformF32& affineTransform = S2DAffineTransformF32()) const;

					S2DSizeF32	getTextSize(const CString& string, const Font& font) const;
					void		drawText(const CString& string, const Font& font, const S2DPointF32& point,
										const CColor& color, TextPositioning textPositioning = kTextPositioningCenter,
										const OV<OutlineInfo>& outlineInfo = OV<OutlineInfo>()) const;

	// Properties
	private:
		Internals*	mInternals;
};
