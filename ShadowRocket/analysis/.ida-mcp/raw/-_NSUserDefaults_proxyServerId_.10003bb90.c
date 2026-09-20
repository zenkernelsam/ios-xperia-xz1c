// -[NSUserDefaults proxyServerId] @ 0x10003bb90
NSString *__cdecl -[NSUserDefaults proxyServerId](NSUserDefaults *self, SEL a2)
{
  return -[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.SelectedServerUUID"));
}
