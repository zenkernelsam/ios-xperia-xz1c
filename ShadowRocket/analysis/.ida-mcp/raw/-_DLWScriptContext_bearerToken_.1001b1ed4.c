// -[DLWScriptContext bearerToken] @ 0x1001b1ed4
DLWBearerToken *__cdecl -[DLWScriptContext bearerToken](DLWScriptContext *self, SEL a2)
{
  DLWBearerToken *bearerToken; // x0
  DLWBearerToken *v4; // x0
  DLWBearerToken *v5; // x8

  bearerToken = self->_bearerToken;
  if ( !bearerToken )
  {
    v4 = objc_alloc_init(&OBJC_CLASS___DLWBearerToken);
    v5 = self->_bearerToken;
    self->_bearerToken = v4;
    objc_release(v5);
    bearerToken = self->_bearerToken;
  }
  return objc_retainAutoreleaseReturnValue(bearerToken);
}
