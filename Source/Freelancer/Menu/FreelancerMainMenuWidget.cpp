// Freelancer — main menu widget, built in C++ (no Widget Blueprint).

#include "Menu/FreelancerMainMenuWidget.h"
#include "Menu/FreelancerMenuPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// Colours: pale text over a dusk scene, buttons nearly invisible until hovered.
	const FLinearColor TextColor(0.92f, 0.88f, 0.80f, 1.f);
	const FLinearColor DimTextColor(0.92f, 0.88f, 0.80f, 0.35f);
	const FLinearColor ButtonNormal(0.f, 0.f, 0.f, 0.f);
	const FLinearColor ButtonHovered(1.f, 0.85f, 0.6f, 0.15f);
	const FLinearColor ButtonPressed(1.f, 0.85f, 0.6f, 0.3f);
}

void UFreelancerMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Root: a canvas filling the screen, with one column anchored to the left-centre.
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column);
	ColumnSlot->SetAnchors(FAnchors(0.f, 0.5f));      // left edge, vertical centre
	ColumnSlot->SetAlignment(FVector2D(0.f, 0.5f));
	ColumnSlot->SetPosition(FVector2D(120.f, 0.f));   // 120 px in from the left
	ColumnSlot->SetAutoSize(true);

	// Title
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
	Title->SetText(FText::FromString(TEXT("FREELANCER")));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.Size = 56;
	TitleFont.LetterSpacing = 400;
	Title->SetFont(TitleFont);
	Title->SetColorAndOpacity(FSlateColor(TextColor));
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 48.f));

	// Buttons
	NewGameButton = AddMenuButton(Column, FText::FromString(TEXT("New Game")));
	ContinueButton = AddMenuButton(Column, FText::FromString(TEXT("Continue")));
	SettingsButton = AddMenuButton(Column, FText::FromString(TEXT("Settings")));
	QuitButton = AddMenuButton(Column, FText::FromString(TEXT("Quit")));

	NewGameButton->OnClicked.AddDynamic(this, &UFreelancerMainMenuWidget::HandleNewGame);
	ContinueButton->OnClicked.AddDynamic(this, &UFreelancerMainMenuWidget::HandleContinue);
	SettingsButton->OnClicked.AddDynamic(this, &UFreelancerMainMenuWidget::HandleSettings);
	QuitButton->OnClicked.AddDynamic(this, &UFreelancerMainMenuWidget::HandleQuit);

	// Status line (empty until something needs saying)
	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Status"));
	FSlateFontInfo StatusFont = StatusText->GetFont();
	StatusFont.Size = 16;
	StatusText->SetFont(StatusFont);
	StatusText->SetColorAndOpacity(FSlateColor(DimTextColor));
	UVerticalBoxSlot* StatusSlot = Column->AddChildToVerticalBox(StatusText);
	StatusSlot->SetPadding(FMargin(16.f, 32.f, 0.f, 0.f));
}

UButton* UFreelancerMainMenuWidget::AddMenuButton(UVerticalBox* Column, const FText& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());

	// Flat buttons: no image, just a tint that appears on hover/focus.
	FButtonStyle Style = Button->GetStyle();
	Style.Normal.TintColor = FSlateColor(ButtonNormal);
	Style.Hovered.TintColor = FSlateColor(ButtonHovered);
	Style.Pressed.TintColor = FSlateColor(ButtonPressed);
	Style.Disabled.TintColor = FSlateColor(ButtonNormal);
	Style.Normal.DrawAs = Style.Hovered.DrawAs = Style.Pressed.DrawAs = ESlateBrushDrawType::Box;
	Button->SetStyle(Style);

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(Label);
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = 28;
	Font.LetterSpacing = 150;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(TextColor));
	Button->AddChild(Text);

	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button);
	ButtonSlot->SetPadding(FMargin(0.f, 6.f));
	ButtonSlot->SetHorizontalAlignment(HAlign_Left);
	return Button;
}

void UFreelancerMainMenuWidget::SetContinueEnabled(bool bEnabled)
{
	if (ContinueButton)
	{
		ContinueButton->SetIsEnabled(bEnabled);
		ContinueButton->SetRenderOpacity(bEnabled ? 1.f : 0.35f);
	}
}

void UFreelancerMainMenuWidget::ShowStatus(const FText& Message)
{
	if (StatusText)
	{
		StatusText->SetText(Message);
	}
}

AFreelancerMenuPlayerController* UFreelancerMainMenuWidget::GetMenuController() const
{
	return Cast<AFreelancerMenuPlayerController>(GetOwningPlayer());
}

void UFreelancerMainMenuWidget::HandleNewGame()
{
	if (AFreelancerMenuPlayerController* PC = GetMenuController())
	{
		PC->StartNewGame();
	}
}

void UFreelancerMainMenuWidget::HandleContinue()
{
	if (AFreelancerMenuPlayerController* PC = GetMenuController())
	{
		PC->ContinueGame();
	}
}

void UFreelancerMainMenuWidget::HandleSettings()
{
	if (AFreelancerMenuPlayerController* PC = GetMenuController())
	{
		PC->OpenSettings();
	}
}

void UFreelancerMainMenuWidget::HandleQuit()
{
	if (AFreelancerMenuPlayerController* PC = GetMenuController())
	{
		PC->QuitGame();
	}
}
