// -[NSUserDefaults setProxyServerId:] @ 0x10003bb60
void __cdecl -[NSUserDefaults setProxyServerId:](NSUserDefaults *self, SEL a2, id a3)
{
  -[NSUserDefaults setObject:forKey:](self, "setObject:forKey:", a3, CFSTR("group.com.liguangming.SelectedServerUUID"));
}
