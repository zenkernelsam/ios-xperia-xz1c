// -[DLWScriptStream dealloc] @ 0x10011756c
void __cdecl -[DLWScriptStream dealloc](DLWScriptStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSNumber *v4; // x21
  objc_super v5; // [xsp+20h] [xbp-30h] BYREF

  if ( (self->_scriptBlock || self->_pendingMessage || self->_httpParser) && byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      0,
      CFSTR("script stream <%@> dealloc with retained state scriptBlock=%d pendingMessage=%d httpParser=%d"),
      v4,
      self->_scriptBlock != 0,
      self->_pendingMessage != 0,
      self->_httpParser != 0);
    objc_release(v4);
    objc_release(v3);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWScriptStream;
  -[DLWScriptStream dealloc](&v5, "dealloc");
}
