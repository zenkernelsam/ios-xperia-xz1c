// -[DLWScriptStream urlDetector] @ 0x1001178ec
DLWURLChangeDetector *__cdecl -[DLWScriptStream urlDetector](DLWScriptStream *self, SEL a2)
{
  DLWURLChangeDetector *urlDetector; // x0
  DLWURLChangeDetector *v4; // x0
  DLWURLChangeDetector *v5; // x8

  urlDetector = self->_urlDetector;
  if ( !urlDetector )
  {
    v4 = (DLWURLChangeDetector *)objc_opt_new(&OBJC_CLASS___DLWURLChangeDetector, a2);
    v5 = self->_urlDetector;
    self->_urlDetector = v4;
    objc_release(v5);
    urlDetector = self->_urlDetector;
  }
  return objc_retainAutoreleaseReturnValue(urlDetector);
}
