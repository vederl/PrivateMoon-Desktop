#include "settings/sections/settings_privatemoon.h"

#include "extera/extera_config.h"
#include "extera/maw_glass.h"
#include "extera/maw_video_bg.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/layers/generic_box.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "ui/widgets/continuous_sliders.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/boxes/single_choice_box.h"
#include "window/window_session_controller.h"
#include "styles/style_settings.h"
#include "styles/style_menu_icons.h"

namespace Settings {
namespace {

using namespace Builder;

void AddToggle(
		not_null<Ui::VerticalLayout*> container,
		const QString &title,
		const QString &key,
		bool defaultValue = false) {
	const auto btn = container->add(object_ptr<Ui::SettingsButton>(
		container,
		rpl::single(title),
		st::settingsButtonNoIcon));
	btn->toggleOn(rpl::single(Extera::Bool(key, defaultValue)));
	btn->toggledChanges(
	) | rpl::on_next([=](bool checked) {
		Extera::Config::Instance().setBool(key, checked);
		Maw::Glass::InvalidateCache();
		Maw::VideoBg::ClearCaches();
	}, btn->lifetime());
}

void AddPercentSlider(
		not_null<Ui::VerticalLayout*> container,
		const QString &title,
		const QString &key,
		int minVal,
		int maxVal,
		int defaultVal,
		const QString &suffix = u"%"_q) {
	const auto label = container->add(
		object_ptr<Ui::FlatLabel>(
			container,
			rpl::single(u"%1: %2%3"_q
				.arg(title)
				.arg(Extera::Int(key, defaultVal))
				.arg(suffix)),
			st::settingsSubsectionTitle),
		st::settingsSubsectionTitlePadding);
	const auto slider = container->add(
		object_ptr<Ui::MediaSlider>(container, st::settingsSlider),
		st::settingsScalePadding);
	slider->resize(st::settingsSlider.seekSize);
	const auto span = std::max(1, maxVal - minVal);
	const auto cur = std::clamp(Extera::Int(key, defaultVal), minVal, maxVal);
	slider->setValue(float64(cur - minVal) / span);
	slider->setChangeProgressCallback([=](float64 value) {
		const auto v = minVal + int(qRound(value * span));
		label->setText(u"%1: %2%3"_q.arg(title).arg(v).arg(suffix));
		Extera::Config::Instance().setInt(key, v);
		Maw::Glass::InvalidateCache();
	});
	slider->setChangeFinishedCallback([=](float64 value) {
		const auto v = minVal + int(qRound(value * span));
		label->setText(u"%1: %2%3"_q.arg(title).arg(v).arg(suffix));
		Extera::Config::Instance().setInt(key, v);
		Maw::Glass::InvalidateCache();
	});
}

class PrivateMoonSection final : public Section<PrivateMoonSection> {
public:
	PrivateMoonSection(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

PrivateMoonSection::PrivateMoonSection(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> PrivateMoonSection::title() {
	return rpl::single(u"Кастомизации PrivateMoon"_q);
}

void PrivateMoonSection::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);

	AddSubsectionTitle(content, rpl::single(u"Liquid Glass и Прозрачность"_q));
	AddToggle(content, u"Включить Liquid Glass"_q, u"maw_glass"_q, false);
	AddToggle(content, u"True Clear (прозрачное окно)"_q, u"maw_true_clear_enabled"_q, false);
	AddToggle(content, u"Безрамочное окно"_q, u"maw_frameless"_q, false);
	AddToggle(content, u"Стеклянная рамка"_q, u"maw_glass_border"_q, true);
	AddToggle(content, u"Единый атмосферный фон"_q, u"maw_glass_unified_bg"_q, false);
	AddToggle(content, u"MD3 Expressive стиль"_q, u"md3_expressive"_q, false);

	AddPercentSlider(content, u"Прозрачность панелей"_q, u"maw_glass_opacity"_q, 10, 100, 72);
	AddPercentSlider(content, u"Прозрачность пузырей"_q, u"maw_glass_bubble_opacity"_q, 10, 100, 82);
	AddPercentSlider(content, u"Сила размытия"_q, u"maw_glass_blur"_q, 0, 40, 18, u" px"_q);
	AddPercentSlider(content, u"Скругление углов"_q, u"maw_glass_radius"_q, 4, 28, 16, u" px"_q);

	AddDivider(content);
	AddSubsectionTitle(content, rpl::single(u"Аватарки и Обои"_q));

	const auto shapeNames = QStringList{
		u"Круг (стандарт)"_q,
		u"Скруглённый квадрат"_q,
		u"Squircle"_q,
		u"Печенье (Cookie)"_q,
		u"Капля (Blob)"_q,
	};
	const auto shapeBtn = content->add(object_ptr<Ui::SettingsButton>(
		content,
		rpl::single(u"Форма аватарок"_q),
		st::settingsButtonNoIcon));
	shapeBtn->addClickHandler([=] {
		const auto current = std::clamp(
			Extera::Int(u"maw_avatar_shape"_q, 0),
			0,
			int(shapeNames.size() - 1));
		controller()->show(Box([=](not_null<Ui::GenericBox*> box) {
			box->setTitle(rpl::single(u"Форма аватарок"_q));
			const auto group = std::make_shared<Ui::RadiobuttonGroup>(current);
			for (int i = 0; i < shapeNames.size(); ++i) {
				box->addRow(
					object_ptr<Ui::Radiobutton>(
						box,
						group,
						i,
						shapeNames[i],
						st::defaultCheckbox),
					st::boxOptionListPadding);
			}
			box->addButton(rpl::single(u"Сохранить"_q), [=] {
				Extera::Config::Instance().setInt(
					u"maw_avatar_shape"_q,
					group->current());
				Maw::Glass::InvalidateCache();
				box->closeBox();
			});
			box->addButton(rpl::single(u"Отмена"_q), [=] { box->closeBox(); });
		}));
	});

	AddToggle(content, u"Поворот формы аватарок"_q, u"maw_avatar_rotate"_q, false);
	AddPercentSlider(content, u"Стиль Studio GPU обоев (0 = выкл)"_q, u"maw_studio_bg_style"_q, 0, 6, 0, u""_q);
	AddToggle(content, u"Живые / видео-обои"_q, u"maw_video_bg_enabled"_q, false);

	AddDivider(content);
	AddSubsectionTitle(content, rpl::single(u"Панели и Виджеты"_q));
	AddToggle(content, u"Dynamic Music Island"_q, u"maw_music_island"_q, true);
	AddToggle(content, u"Быстрая панель чатов снизу"_q, u"maw_quick_chats_bar"_q, false);
	AddToggle(content, u"Котик на поле ввода"_q, u"cats_enabled"_q, false);

	Ui::ResizeFitChild(this, content);
}

} // namespace

Type PrivateMoonId() {
	return PrivateMoonSection::Id();
}

} // namespace Settings
