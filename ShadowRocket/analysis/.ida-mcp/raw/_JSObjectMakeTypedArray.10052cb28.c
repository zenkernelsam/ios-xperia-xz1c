// _JSObjectMakeTypedArray @ 0x10052cb28
// attributes: thunk
JSObjectRef __cdecl JSObjectMakeTypedArray(
        JSContextRef ctx,
        JSTypedArrayType arrayType,
        size_t length,
        JSValueRef *exception)
{
  return _JSObjectMakeTypedArray(ctx, arrayType, length, exception);
}
