// -[DLWDataModification range] @ 0x10001a868
_NSRange __cdecl -[DLWDataModification range](DLWDataModification *self, SEL a2)
{
  _NSRange result; // 0:x0.16

  result.length = self->_range.length;
  result.location = self->_range.location;
  return result;
}
