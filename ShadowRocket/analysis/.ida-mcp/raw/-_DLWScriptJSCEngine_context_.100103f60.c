// -[DLWScriptJSCEngine context] @ 0x100103f60
JSContext *__cdecl -[DLWScriptJSCEngine context](DLWScriptJSCEngine *self, SEL a2)
{
  JSContext *v2; // x0
  JSContext *context; // x0
  JSContext *v5; // x0
  JSContext *v6; // x8

  if ( self->_invalidated )
  {
    v2 = 0;
  }
  else
  {
    context = self->_context;
    if ( !context )
    {
      v5 = (JSContext *)objc_retainAutoreleasedReturnValue(-[DLWScriptJSCEngine createJSContext](self, "createJSContext"));
      v6 = self->_context;
      self->_context = v5;
      objc_release(v6);
      context = self->_context;
    }
    v2 = objc_retain(context);
  }
  return objc_autoreleaseReturnValue(v2);
}
