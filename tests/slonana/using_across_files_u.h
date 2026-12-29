#pragma once
namespace common { struct Hash { int v; }; }
namespace net { namespace gossip {
using namespace common;
struct U { static Hash h(); };
} }
