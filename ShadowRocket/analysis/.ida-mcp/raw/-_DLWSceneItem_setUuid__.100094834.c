// -[DLWSceneItem setUuid:] @ 0x100094834
void __cdecl -[DLWSceneItem setUuid:](DLWSceneItem *self, SEL a2, id a3)
{
  -[DLWSceneItem setObject:forKeyedSubscript:](self, "setObject:forKeyedSubscript:", a3, CFSTR("uuid"));
}
