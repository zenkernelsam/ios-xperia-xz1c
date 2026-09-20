// _JSObjectMakeTypedArrayWithBytesNoCopy @ 0x10052cb34
// attributes: thunk
JSObjectRef __cdecl JSObjectMakeTypedArrayWithBytesNoCopy(
        JSContextRef ctx,
        JSTypedArrayType arrayType,
        void *bytes,
        size_t byteLength,
        JSTypedArrayBytesDeallocator bytesDeallocator,
        void *deallocatorContext,
        JSValueRef *exception)
{
  return _JSObjectMakeTypedArrayWithBytesNoCopy(
           ctx,
           arrayType,
           bytes,
           byteLength,
           bytesDeallocator,
           deallocatorContext,
           exception);
}
