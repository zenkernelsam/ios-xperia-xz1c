// -[NSUserDefaults proxyServerName] @ 0x10003bb70
NSString *__cdecl -[NSUserDefaults proxyServerName](NSUserDefaults *self, SEL a2)
{
  return -[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.SelectedServerName"));
}
