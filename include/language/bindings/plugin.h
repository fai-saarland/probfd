#ifndef LANGUAGE_BINDINGS_PLUGIN_H
#define LANGUAGE_BINDINGS_PLUGIN_H

#include <memory>
#include <string>

namespace language::bindings {
class Feature;

class Plugin {
protected:
    Plugin() = default;

public:
    virtual ~Plugin() = default;

    virtual std::shared_ptr<Feature> create_feature() const = 0;
};

template <typename T>
class FeaturePlugin : public Plugin {
public:
    std::shared_ptr<Feature> create_feature() const override
    {
        return std::make_shared<T>();
    }
};

class SubcategoryPlugin {
    std::string subcategory_name;
    std::string title;
    std::string synopsis;

public:
    explicit SubcategoryPlugin(const std::string& subcategory);

    void document_title(const std::string& title);
    void document_synopsis(const std::string& synopsis);

    std::string get_subcategory_name() const;
    std::string get_title() const;
    std::string get_synopsis() const;
};
} // namespace language::bindings

#endif
