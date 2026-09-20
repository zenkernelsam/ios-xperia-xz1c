// __ZN11ReedSolomonC2Eii @ 0x1003f9134
void __fastcall ReedSolomon::ReedSolomon(ReedSolomon *this, inversionTree *a2, int a3)
{
  inversionTree *p_tree; // x20
  void *v5; // x8
  __int64 v6; // x9
  __int128 v7; // [xsp+0h] [xbp-60h] BYREF
  void *v8; // [xsp+10h] [xbp-50h]
  __int64 v9; // [xsp+18h] [xbp-48h]
  vector<std::shared_ptr<inversionNode>, std::allocator<std::shared_ptr<inversionNode>>> v10; // [xsp+20h] [xbp-40h] BYREF
  vector<std::shared_ptr<inversionNode>, std::allocator<std::shared_ptr<inversionNode>>> *v11; // [xsp+38h] [xbp-28h] BYREF

  this->m_parityShards = a3;
  this->m_totalShards = a3 + (_DWORD)a2;
  *(_OWORD *)&this->m.data.__begin_ = 0u;
  *(_OWORD *)&this->tree.m_root.m_matrix.data.__begin_ = 0u;
  p_tree = &this->tree;
  this->m_dataShards = (int)a2;
  *(_OWORD *)&this->m.data.var0.__cap_ = 0u;
  *(_OWORD *)&this->tree.m_root.m_matrix.data.var0.__cap_ = 0u;
  *(_OWORD *)&this->tree.m_root.m_children.__begin_ = 0u;
  *(_OWORD *)&this->tree.m_root.m_children.var0.__cap_ = 0u;
  *(_OWORD *)&this->parity.__end_ = 0u;
  inversionTree::newInversionTree(a2, a3, (__int64)&v7);
  sub_100171190(p_tree);
  *(_OWORD *)&this->tree.m_root.m_matrix.data.__begin_ = v7;
  v5 = v8;
  v6 = v9;
  v8 = 0;
  v7 = 0u;
  this->tree.m_root.m_matrix.data.var0.__cap_ = v5;
  *(_QWORD *)&this->tree.m_root.m_matrix.rows = v6;
  sub_100171190(&this->tree.m_root.m_children);
  this->tree.m_root.m_children = v10;
  memset(&v10, 0, sizeof(v10));
  v11 = &v10;
  sub_100171244(&v11);
  v11 = (vector<std::shared_ptr<inversionNode>, std::allocator<std::shared_ptr<inversionNode>>> *)&v7;
  sub_100171244(&v11);
}
