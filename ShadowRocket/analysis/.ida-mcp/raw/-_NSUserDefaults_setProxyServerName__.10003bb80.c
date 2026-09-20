// -[NSUserDefaults setProxyServerName:] @ 0x10003bb80
void __cdecl -[NSUserDefaults setProxyServerName:](NSUserDefaults *self, SEL a2, id a3)
{
  -[NSUserDefaults setObject:forKey:](self, "setObject:forKey:", a3, CFSTR("group.com.liguangming.SelectedServerName"));
}
