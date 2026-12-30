#include <assist/sofaplugin/AssistIndexFileLoader.h>

#include <sofa/core/ObjectFactory.h>

#include <fstream>
#include <sstream>
#include <string>

namespace assist::sofaplugin {

AssistIndexFileLoader::AssistIndexFileLoader()
    : d_filename(initData(&d_filename, "filename", "Input file of integer indices"))
    , d_indices(initData(&d_indices, "indices", "Parsed integer indices"))
{
}

void AssistIndexFileLoader::init()
{
    const std::string filename = d_filename.getFullPath();
    std::ifstream input(filename);
    if (!input) {
        msg_error() << "Cannot open index file " << filename;
        return;
    }

    std::ostringstream contents;
    contents << input.rdbuf();
    std::string text = contents.str();
    for (char& ch : text)
        if (ch == ',' || ch == ';') ch = ' ';

    std::istringstream values(text);
    sofa::type::vector<int> indices;
    int value;
    while (values >> value) indices.push_back(value);
    if (!values.eof()) {
        msg_error() << "Invalid index in file " << filename;
        return;
    }
    d_indices.setValue(indices);
}

namespace {
[[maybe_unused]] const bool registered = [] {
    sofa::core::ObjectRegistrationData registration(
        "Load integer indices for a SOFA mesh subset from a text file");
    registration.add<AssistIndexFileLoader>();
    sofa::core::ObjectFactory::getInstance()->registerObjects(registration);
    return true;
}();
} // namespace

} // namespace assist::sofaplugin
