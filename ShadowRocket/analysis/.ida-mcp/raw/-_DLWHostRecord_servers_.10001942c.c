// -[DLWHostRecord servers] @ 0x10001942c
id __cdecl -[DLWHostRecord servers](DLWHostRecord *self, SEL a2)
{
  NSArray *servers; // x0
  NSArray **p_servers; // x21
  NSString *v5; // x20
  NSArray *v6; // x0
  NSArray *v7; // x8

  p_servers = &self->_servers;
  servers = self->_servers;
  if ( !servers )
  {
    if ( -[DLWHostRecord isServer](self, "isServer") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWHostRecord value](self, "value"));
      v6 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWHostRecord parseServersWithValue:](self, "parseServersWithValue:", v5));
      v7 = self->_servers;
      self->_servers = v6;
      objc_release(v7);
      objc_release(v5);
    }
    else
    {
      p_servers = (NSArray **)&__NSArray0__;
    }
    servers = *p_servers;
  }
  return objc_retainAutoreleaseReturnValue(servers);
}
