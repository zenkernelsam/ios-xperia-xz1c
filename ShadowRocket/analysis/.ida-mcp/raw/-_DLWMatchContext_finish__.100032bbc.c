// -[DLWMatchContext finish:] @ 0x100032bbc
void __cdecl -[DLWMatchContext finish:](DLWMatchContext *self, SEL a2, id a3)
{
  id v4; // x19
  void (__fastcall **completion)(id, id); // x0
  DLWRuleResult *result; // x0
  DLWLogicalRuleMeta *meta; // x0
  NSArray *rules; // x0
  DLWMatchContext *selfRef; // x0

  v4 = objc_retain(a3);
  completion = (void (__fastcall **)(id, id))self->_completion;
  if ( v4 && completion )
  {
    if ( self->_resolved )
    {
      objc_msgSend(v4, "markResolved");
      completion = (void (__fastcall **)(id, id))self->_completion;
    }
    completion[2](completion, v4);
    completion = (void (__fastcall **)(id, id))self->_completion;
  }
  self->_completion = 0;
  objc_release(completion);
  result = self->_result;
  self->_result = 0;
  objc_release(result);
  meta = self->_meta;
  self->_meta = 0;
  objc_release(meta);
  rules = self->_rules;
  self->_rules = 0;
  objc_release(rules);
  objc_storeWeak((id *)&self->_owner, 0);
  selfRef = self->_selfRef;
  self->_selfRef = 0;
  objc_release(selfRef);
  objc_release(v4);
}
