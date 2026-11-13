#pragma once

namespace assist::sofaplugin {

// Semantic category shared by ASSIST graph nodes representing a SOFA graph.
// Editors can associate presentation (notably the historical orange color)
// with this type without testing concrete SOFA classes or linking assist_core
// to an editor implementation.
struct SofaNodeCategory {};

} // namespace assist::sofaplugin
