#pragma once
static bool preferencesOpen=false;static int preferencesTab=0;
static void sectionLabel(const wstring&label,float y){text(label,24,y,W-48,24,12,0xA8A8AD,true);}
static void preferenceRow(int id,const wstring&title,const wstring&description,bool enabled,float y){fill(22,y,W-44,65,0x19191D,1,10);text(title,36,y+10,W-116,23,13,0xF0F0F2,true);text(description,36,y+34,W-116,20,10,0x96969E);float x=W-68;fill(x,y+23,30,18,enabled?0xE8E8EC:0x424248,1,9);fill(x+(enabled?16:3),y+26,12,12,enabled?0x18181B:0xC3C3CA,1,6);hits.push_back({id,RectF(22,y,W-22,y+65)});}
static void drawPreferences(){
text(L"Configurações",22,89,W-146,32,23,0xF3F3F5,true);button(120,L"Voltar",W-109,89,87,34,0x25252B);
text(L"Personalize sua janela e seus atalhos.",23,126,W-46,22,12,0xA0A0A8);
const wchar_t*tabs[]={L"Aparência",L"Atalhos",L"Ações"};float tabWidth=(W-52)/3;for(int i=0;i<3;i++)button(121+i,tabs[i],22+i*(tabWidth+4),163,tabWidth,34,preferencesTab==i?0x35353D:0x17171B,preferencesTab==i?0xFFFFFF:0xA3A3AC);
if(preferencesTab==0){
preferenceRow(130,L"Animar emotes",L"Twitch, 7TV, BetterTTV e FFZ",animateEmotes,215);
preferenceRow(131,L"Fundo por mensagem",L"Bloco único para todas as linhas do comentário",lineBackground,290);
preferenceRow(5,L"Sempre no topo",L"Mantém o chat acima de outras janelas",topmost,365);
fill(22,445,W-44,111,0x19191D,1,10);slider(7,L"Fundo",background,0,100,465,L"%");slider(8,L"Texto",fontSize,11,26,511,L" px");
text(L"O modo privado fica disponível na tela principal.",24,573,W-48,36,11,0x9999A1);
}else if(preferencesTab==1){
const wchar_t*labels[]={L"Só chat · global",L"Liberar / recuperar mouse",L"Ocultar / mostrar janela",L"Só chat · janela em foco"};
for(int i=0;i<4;i++){float y=215+i*73.f;bool capturing=captureBinding==i;int id=140+i;fill(22,y,W-44,63,0x19191D,1,10);text(labels[i],36,y+10,W-136,21,12,0xE4E4E8,true);text(capturing?L"Pressione a nova combinação…":bindingName(bindings[i]),36,y+34,W-136,21,12,capturing?0xFFFFFF:0xA6A6AF);float bx=W-72,by=y+13.5f;fill(bx,by,36,36,capturing?0x484848:hover==id?0x3C3C3C:0x292929,1,8);if(capturing){color(0xEEEEEE);drawTarget->DrawRoundedRectangle(RoundedRect(RectF(bx+.5f,by+.5f,bx+35.5f,by+35.5f),8,8),brush,1);}color(0xEEEEEE);drawUiIcon(drawTarget,brush,iconStroke,capturing?UiIcon::Close:UiIcon::Keyboard,bx+9,by+9,18);hits.push_back({id,RectF(bx,by,bx+36,by+36)});}
text(captureBinding>=0?L"Esc cancela · F1–F24 ou modificadores + letra/número":L"Clique no botão à direita para editar. Salvo automaticamente.",24,518,W-48,38,10,0xA4A4AC);
}else{
sectionLabel(L"CANAL E MENSAGENS",216);button(150,L"Atualizar emotes",22,251,W-44,40,0x202026);button(151,L"Limpar mensagens",22,301,W-44,40,0x202026);button(152,L"Abrir canal na Twitch",22,351,W-44,40,0x202026);button(153,L"Copiar diagnóstico",22,401,W-44,40,0x202026);button(154,L"Verificar atualizações",22,451,W-44,40,0x202026);
text(L"Luma Chat "+wide(LUMA_VERSION_STR),24,510,W-48,25,14,0xECECF0,true);text(updateService?updateService->text():L"Atualizações desativadas no teste",24,540,W-48,45,11,0xA0A0A8);
}
fill(22,H-81,W-44,1,0x33333A);text(preferencesMessage.empty()?L"As preferências são salvas neste computador.":preferencesMessage,24,H-63,W-48,48,11,0xB8B8C0);
}


