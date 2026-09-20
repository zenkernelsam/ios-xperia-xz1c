// -[DLWMuxSessionGroup setIdleOptionWithString:] @ 0x10000aa78 size=0x144
void __cdecl -[DLWMuxSessionGroup setIdleOptionWithString:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  void *v4; // x20
  void *v5; // x21
  void *v6; // x21
  void *v7; // x21
  double idleCheckInterval; // d0

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "componentsSeparatedByString:", CFSTR(",")));
  if ( objc_msgSend(v4, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectAtIndexedSubscript:", 0));
    self->_idleCheckInterval = (double)(int)objc_msgSend(v5, "intValue");
    objc_release(v5);
    if ( (unsigned __int64)objc_msgSend(v4, "count") >= 2 )
    {
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectAtIndexedSubscript:", 1));
      self->_idleSessionTimeout = (double)(int)objc_msgSend(v6, "intValue");
      objc_release(v6);
      if ( (unsigned __int64)objc_msgSend(v4, "count") >= 3 )
      {
        v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectAtIndexedSubscript:", 2));
        self->_minIdleSession = (int)objc_msgSend(v7, "intValue");
        objc_release(v7);
      }
    }
  }
  idleCheckInterval = self->_idleCheckInterval;
  if ( idleCheckInterval < 5.0 )
  {
    idleCheckInterval = (double)(arc4random_uniform(0xFu) + 15);
    self->_idleCheckInterval = idleCheckInterval;
  }
  if ( self->_idleSessionTimeout < 5.0 )
    self->_idleSessionTimeout = idleCheckInterval;
  if ( self->_minIdleSession <= 0 )
    self->_minIdleSession = 1;
  objc_release(v4);
}