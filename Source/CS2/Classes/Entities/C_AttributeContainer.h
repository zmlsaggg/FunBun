#pragma once

#include "C_EconItemView.h"

namespace cs2
{

// The item view is embedded in the client's attribute container.
struct C_AttributeContainer {
    using m_Item = C_EconItemView;
};

}
