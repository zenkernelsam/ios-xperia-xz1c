// -[DLWScriptJSCBridge makeUtils] @ 0x100103064
id __cdecl -[DLWScriptJSCBridge makeUtils](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptUtilsBridge *utils; // x0
  DLWScriptUtilsBridge *v4; // x0
  DLWScriptUtilsBridge *v5; // x8

  utils = self->_utils;
  if ( !utils )
  {
    v4 = (DLWScriptUtilsBridge *)objc_opt_new(&OBJC_CLASS___DLWScriptUtilsBridge, a2);
    v5 = self->_utils;
    self->_utils = v4;
    objc_release(v5);
    utils = self->_utils;
  }
  return objc_autoreleaseReturnValue(objc_retain(utils));
}
