#include "OptionsPane.h"
#include "OptionsGroup.h"
#include "OptionsItem.h"
#include "Button.h"
#include "ImageButton.h"
#include "Slider.h"
#include "../../Minecraft.h"
#include "../Gui.h"
#include "../Screen.h"
#include "../../../platform/input/Mouse.h"
#include <algorithm>

OptionsPane::OptionsPane() : scrollOffset(0), contentHeight(0), dragging(false), dragY(0) {

}

void OptionsPane::setupPositions() {
	int currentHeight = y + 1 - scrollOffset;
	for(std::vector<GuiElement*>::iterator it = children.begin(); it != children.end(); ++it ) {
		(*it)->width = width;
		(*it)->y = currentHeight;
		(*it)->x = x;
		(*it)->setupPositions();
		currentHeight += (*it)->height + 1;
	}
    contentHeight = currentHeight - y + scrollOffset;
    int bounded = std::max(0,std::min(scrollOffset,std::max(0,contentHeight-height)));
    if(bounded!=scrollOffset){scrollOffset=bounded;setupPositions();}
}

bool OptionsPane::canScroll(int direction) const {
    return direction<0?scrollOffset>0:scrollOffset<std::max(0,contentHeight-height);
}
void OptionsPane::scrollPage(int direction){
    scrollOffset=std::max(0,std::min(scrollOffset+direction*std::max(20,height-20),std::max(0,contentHeight-height)));
    setupPositions();
}
void OptionsPane::scrollBy(int delta){
    scrollOffset=std::max(0,std::min(scrollOffset+delta,std::max(0,contentHeight-height)));
    setupPositions();
}
void OptionsPane::render(Minecraft* minecraft,int xm,int ym){
    GLint previous[4];glGetIntegerv(GL_SCISSOR_BOX,previous);
    const GLboolean enabled=glIsEnabled(GL_SCISSOR_TEST);
    glEnable2(GL_SCISSOR_TEST);
    glScissor(int(Gui::GuiScale*x),minecraft->height-int(Gui::GuiScale*(y+height)),int(Gui::GuiScale*width),int(Gui::GuiScale*height));
    super::render(minecraft,xm,ym);
    glScissor(previous[0],previous[1],previous[2],previous[3]);
    if(!enabled)glDisable2(GL_SCISSOR_TEST);
}
void OptionsPane::mouseClicked(Minecraft* minecraft,int px,int py,int button){
    if(px>=x&&px<x+width&&py>=y&&py<y+height){
        // Start drag-scroll only when the press is NOT on an interactive widget
        // (slider/button); those keep their own gestures. Containers are layout
        // only, so a press on a label/empty area still starts a drag.
        dragging = (button == MouseAction::ACTION_LEFT) && !isOverInteractive(px, py);
        dragY = py;
        super::mouseClicked(minecraft,px,py,button);
    }
}
void OptionsPane::mouseReleased(Minecraft* minecraft,int px,int py,int button){
    super::mouseReleased(minecraft,px,py,button);
    dragging = false;
}
void OptionsPane::tick(Minecraft* minecraft){
    // Drag-to-scroll: desktop drag and Android touch both arrive as Mouse LEFT
    // events, so Mouse::getY() tracks the pointer on both platforms. Convert to
    // screen GUI space (same mapping Screen::mouseEvent uses) so the delta is
    // consistent with the press position.
    if(dragging && minecraft->screen != NULL){
        int px = Mouse::getX();
        int py = Mouse::getY();
        minecraft->screen->toGUICoordinate(px, py);
        int dy = py - dragY;
        if(dy != 0){
            scrollBy(-dy);
            dragY = py;
        }
    }
    super::tick(minecraft);
}
bool OptionsPane::isOverInteractive(int px, int py) const{
    return isOverInteractiveDeep(children, px, py);
}
bool OptionsPane::isOverInteractiveDeep(const std::vector<GuiElement*>& elements, int px, int py) const{
    for(auto* child : elements){
        if(!child->visible) continue;
        if(auto* container = dynamic_cast<GuiElementContainer*>(child)){
            // OptionsGroup/OptionsItem are layout containers; recurse to find
            // the actual widget rather than treating the whole row as a target.
            if(isOverInteractiveDeep(container->getChildren(), px, py)) return true;
        } else if(child->pointInside(px, py)){
            // Leaf widget (Slider, OptionButton, ...): interactive.
            return true;
        }
    }
    return false;
}

OptionsGroup& OptionsPane::createOptionsGroup( std::string label ) {
	OptionsGroup* newGroup = new OptionsGroup(label);
	children.push_back(newGroup);
	// create and return a new group index
	return *newGroup;
}

void OptionsPane::createToggle( unsigned int group, std::string label, const Options::Option* option ) {
// 	if(group > children.size()) return;
// 	ImageDef def;
// 	def.setSrc(IntRectangle(160, 206, 39, 20));
// 	def.name = "gui/touchgui.png";
// 	def.width = 39 * 0.7f;
// 	def.height = 20 * 0.7f;
// 	OptionButton* element = new OptionButton(option);
// 	element->setImageDef(def, true);
// 	OptionsItem* item = new OptionsItem(label, element);
// 	((OptionsGroup*)children[group])->addChild(item);
// 	setupPositions();
}

void OptionsPane::createProgressSlider( Minecraft* minecraft, unsigned int group, std::string label, const Options::Option* option, float progressMin/*=1.0f*/, float progressMax/*=1.0f */ ) {
// 	if(group > children.size()) return;
// 	Slider* element = new Slider(minecraft, option, progressMin, progressMax);
// 	element->width = 100;
// 	element->height = 20;
// 	OptionsItem* item = new OptionsItem(label, element);
// 	((OptionsGroup*)children[group])->addChild(item);
// 	setupPositions();
}

void OptionsPane::createStepSlider( Minecraft* minecraft, unsigned int group, std::string label, const Options::Option* option, const std::vector<int>& stepVec ) {
// 	if(group > children.size()) return;
// 	Slider* element = new Slider(minecraft, option, stepVec);
// 	element->width = 100;
// 	element->height = 20;
// 	sliders.push_back(element);
// 	OptionsItem* item = new OptionsItem(label, element);
// 	((OptionsGroup*)children[group])->addChild(item);
// 	setupPositions();
}
