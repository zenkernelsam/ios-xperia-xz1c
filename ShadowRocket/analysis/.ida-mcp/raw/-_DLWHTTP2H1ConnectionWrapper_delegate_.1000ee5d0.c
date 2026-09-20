// -[DLWHTTP2H1ConnectionWrapper delegate] @ 0x1000ee5d0
DLWHTTP2H1ConnectionWrapperDelegate *__cdecl -[DLWHTTP2H1ConnectionWrapper delegate](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2)
{
  return (DLWHTTP2H1ConnectionWrapperDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
