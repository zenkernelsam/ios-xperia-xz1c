// -[DLWServer setPluginParam:] @ 0x100069e28
void __cdecl -[DLWServer setPluginParam:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pluginParam, a3);
}
