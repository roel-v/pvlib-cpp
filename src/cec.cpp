// Adapter based on pvlib-python 0.16.1 ivtools/sdm/cec.py (LICENSE.pvlib).
#include <pvlib/cec.hpp>
#include <memory>
#include <stdexcept>
extern "C" {
void *ssc_data_create();
void ssc_data_free(void *);
void ssc_data_set_string(void *, const char *, const char *);
void ssc_data_set_number(void *, const char *, double);
int ssc_data_get_number(void *, const char *, double *);
void *ssc_module_create(const char *);
void ssc_module_free(void *);
int ssc_module_exec(void *, void *);
}
namespace pvlib::ivtools {
Cec fit_cec_sam(const std::string &type, double vm, double im, double voc, double isc, double alpha,
                double beta, double gamma, double cells, double reference) {
    std::unique_ptr<void, decltype(&ssc_data_free)> data(ssc_data_create(), ssc_data_free);
    std::unique_ptr<void, decltype(&ssc_module_free)> module(ssc_module_create("6parsolve"),
                                                             ssc_module_free);
    if (!data || !module)
        throw std::runtime_error("SSC 6parsolve unavailable");
    ssc_data_set_string(data.get(), "celltype", type.c_str());
    auto set = [&](const char *key, double number) {
        ssc_data_set_number(data.get(), key, number);
    };
    set("Vmp", vm);
    set("Imp", im);
    set("Voc", voc);
    set("Isc", isc);
    set("alpha_isc", alpha);
    set("beta_voc", beta);
    set("gamma_pmp", gamma);
    set("Nser", cells);
    set("Tref", reference);
    if (!ssc_module_exec(module.get(), data.get()))
        throw std::runtime_error("CEC estimation failed");
    auto get = [&](const char *key) {
        double value;
        if (!ssc_data_get_number(data.get(), key, &value))
            throw std::runtime_error("Missing SSC result");
        return value;
    };
    return {get("Il"), get("Io"), get("Rs"), get("Rsh"), get("a"), get("Adj")};
}
} // namespace pvlib::ivtools
