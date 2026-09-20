// -[DLWMatchContext owner] @ 0x100032c88
DLWLogicalRuleMeta *__cdecl -[DLWMatchContext owner](DLWMatchContext *self, SEL a2)
{
  return (DLWLogicalRuleMeta *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_owner));
}
