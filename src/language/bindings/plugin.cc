#include "language/bindings/plugin.h"

using namespace std;

namespace language::bindings {

SubcategoryPlugin::SubcategoryPlugin(const string& subcategory)
    : subcategory_name(subcategory)
{
}

void SubcategoryPlugin::document_title(const string& title)
{
    this->title = title;
}

void SubcategoryPlugin::document_synopsis(const string& synopsis)
{
    this->synopsis = synopsis;
}

string SubcategoryPlugin::get_subcategory_name() const
{
    return subcategory_name;
}

string SubcategoryPlugin::get_title() const
{
    return title;
}

string SubcategoryPlugin::get_synopsis() const
{
    return synopsis;
}

} // namespace language::bindings
