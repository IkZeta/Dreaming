#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Input/Events.h"

/**
 * Detecta si el jugador está usando teclado/ratón o mando,
 * para mostrar las teclas correctas en pantalla y el cursor solo cuando toca.
 */
class FDreamInputDeviceTracker : public IInputProcessor
{
public:
	bool IsUsingGamepad() const { return bUsingGamepad; }

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		bUsingGamepad = InKeyEvent.GetKey().IsGamepadKey();
		return false;
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
	{
		if (InAnalogInputEvent.GetKey().IsGamepadKey() && FMath::Abs(InAnalogInputEvent.GetAnalogValue()) > 0.3f)
		{
			bUsingGamepad = true;
		}
		return false;
	}

	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		if (MouseEvent.GetCursorDelta().SizeSquared() > 4.f)
		{
			bUsingGamepad = false;
		}
		return false;
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		bUsingGamepad = false;
		return false;
	}

	virtual const TCHAR* GetDebugName() const override { return TEXT("DreamInputDeviceTracker"); }

private:
	bool bUsingGamepad = false;
};
