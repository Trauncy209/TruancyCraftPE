#include "BrewingStandScreen.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../Font.h"
#include "../../../world/level/Level.h"
#include <algorithm>
#include <sstream>
BrewingStandScreen::BrewingStandScreen(Player*,BrewingStandTileEntity* s):BaseContainerScreen(new BrewingStandMenu(s)),stand(s),selected(3),page(0),remoteOwned(s->clientSideOnly) {}
BrewingStandScreen::~BrewingStandScreen() {
    for(size_t i=0;i<owned.size();++i)delete owned[i];
    delete menu;if(remoteOwned)delete stand;
}
void BrewingStandScreen::init() {
    BaseContainerScreen::init();
    for(size_t i=0;i<owned.size();++i)delete owned[i];owned.clear();buttons.clear();
    const int cell=(width-20)/4;
    for(int i=0;i<4;++i)owned.push_back(new Button(i,10+i*cell,28,cell-4,28,i==3?"Ingredient":"Bottle"));
    owned.push_back(new Button(10,10,60,width/2-14,22,"Take selected"));
    owned.push_back(new Button(11,width/2+4,60,width/2-14,22,"Close"));
    const int rowHeight=std::max(20,(height-126)/3);
    for(int i=0;i<9;++i)owned.push_back(new Button(100+i,10+(i%3)*(width-20)/3,90+(i/3)*rowHeight,(width-20)/3-4,rowHeight-2,""));
    owned.push_back(new Button(12,10,height-28,60,22,"Prev"));
    owned.push_back(new Button(13,width-70,height-28,60,22,"Next"));
    buttons=owned;refresh();
}
void BrewingStandScreen::refresh() {
    for(int s=0;s<4;++s)owned[s]->selected=s==selected;
    Inventory* inv=minecraft->player->inventory;
    for(int i=0;i<9;++i) {
        int slot=Inventory::MAX_SELECTION_SIZE+page*9+i;
        Button* b=owned[6+i];ItemInstance* item=slot<inv->getContainerSize()?inv->getItem(slot):NULL;
        b->active=item&&!item->isNull()&&item->count>0;
        b->msg="";
    }
}
void BrewingStandScreen::tick() {
    BaseContainerScreen::tick();
    // Local stand may be removed while this screen is open: close through the
    // existing menu invalidation path, never dereference it after destruction.
    refresh();
}
void BrewingStandScreen::render(int x,int y,float a) {
    renderBackground();refresh();BaseContainerScreen::render(x,y,a);
    std::ostringstream title;title<<"Brewing Stand  ";
    if(stand->brewTime>0)title<<(400-stand->brewTime)/4<<"%";else title<<"Ready";
    drawCenteredString(font,title.str(),width/2,10,0xffffff);
    for(int s=0;s<4;++s) {
        ItemInstance* item=stand->getItem(s);Button* b=owned[s];
        if(item&&!item->isNull()&&item->count>0)ItemRenderer::renderGuiItem(font,minecraft->textures,item,(float)b->x+4,(float)b->y+5,true);
    }
    Inventory* inv=minecraft->player->inventory;
    for(int i=0;i<9;++i) {
        int slot=Inventory::MAX_SELECTION_SIZE+page*9+i;
        ItemInstance* item=slot<inv->getContainerSize()?inv->getItem(slot):NULL;Button* b=owned[6+i];
        if(item&&!item->isNull()&&item->count>0)ItemRenderer::renderGuiItem(font,minecraft->textures,item,(float)b->x+6,(float)b->y+2,true);
    }
}
void BrewingStandScreen::buttonClicked(Button* b) {
    LocalPlayer* p=minecraft->player;
    if(b->id<4) {selected=b->id;refresh();return;}
    if(b->id==11) {p->closeContainer();return;}
    if(b->id==12) {if(page>0)--page;refresh();return;}
    if(b->id==13) {if(Inventory::MAX_SELECTION_SIZE+(page+1)*9<p->inventory->getContainerSize())++page;refresh();return;}
    BrewingStandMenu* brewing=static_cast<BrewingStandMenu*>(menu);
    if(b->id==10) {
        ItemInstance* item=stand->getItem(selected);if(!item||item->count<=0)return;
        if(p->nativeTransactionsEnabled())p->nativeTransfer(menu->containerId,true,selected,-1,item->count);
        else if(!p->level->isClientSide)brewing->transfer(p,true,selected,-1,item->count);
    } else if(b->id>=100&&b->id<109) {
        int slot=Inventory::MAX_SELECTION_SIZE+page*9+b->id-100;
        if(slot>=p->inventory->getContainerSize())return;
        ItemInstance* item=p->inventory->getItem(slot);if(!item||item->count<=0)return;
        ItemInstance proposed=*item;proposed.count=1;
        if(!BrewingStandTileEntity::accepts(selected,proposed))return;
        if(p->nativeTransactionsEnabled())p->nativeTransfer(menu->containerId,false,slot,selected,1);
        else if(!p->level->isClientSide)brewing->transfer(p,false,slot,selected,1);
    }
    refresh();
}
