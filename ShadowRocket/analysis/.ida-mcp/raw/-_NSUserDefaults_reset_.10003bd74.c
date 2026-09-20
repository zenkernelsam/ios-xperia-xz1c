// -[NSUserDefaults reset] @ 0x10003bd74
void __cdecl -[NSUserDefaults reset](NSUserDefaults *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.SelectedServerUUID")));
  v4 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.SelectedServerName")));
  -[NSUserDefaults removePersistentDomainForName:](
    self,
    "removePersistentDomainForName:",
    CFSTR("group.com.liguangming.Shadowrocket"));
  if ( v3 )
  {
    -[NSUserDefaults setObject:forKey:](
      self,
      "setObject:forKey:",
      v3,
      CFSTR("group.com.liguangming.SelectedServerUUID"));
    -[NSUserDefaults setObject:forKey:](
      self,
      "setObject:forKey:",
      v4,
      CFSTR("group.com.liguangming.SelectedServerName"));
    -[NSUserDefaults synchronize](self, "synchronize");
  }
  objc_release(v4);
  objc_release(v3);
}
