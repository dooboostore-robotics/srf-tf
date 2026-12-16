#include <cmath>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_tf/nodes/tf_echo_node.hpp"

#include "test_framework.hpp"

SRF_TEST(tf_echo_rate_change_rebuilds_timer) {  // rate set through the parameter service changes the timer period
  namespace rcl = srf_engine::msgs::rcl_interfaces;
  srf_engine::Context context;
  srf_tf::TfEchoNode echo(context, "tf_echo");
  srf_engine::Node client(context, "tf_echo_client");
  rcl::SetParametersRequest request;
  rcl::Parameter p;
  p.name = "rate";
  p.value.type = static_cast<std::uint8_t>(rcl::ParameterType::Double);
  p.value.double_value = 4.0;
  request.parameters.push_back(p);
  const auto response = client.call_service<rcl::SetParametersRequest, rcl::SetParametersResponse>("tf_echo/set_parameters", request);
  CHECK(!response.results.empty() && response.results[0].successful);
  bool found = false;
  for (const auto& timer : context.timers().stats())
    if (std::abs(timer.period - 0.25) < 1e-9) found = true;
  CHECK(found);
}
