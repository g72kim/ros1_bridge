#include <exception>
#include <string>
#include <tuple>
#include <vector>

// include ROS 1
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#endif
#include "ros/ros.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

// include ROS 2
#include "rclcpp/rclcpp.hpp"

#include "ros1_bridge/bridge.hpp"

int main(int argc, char *argv[]) {
  // Initialize ROS 1
  ros::init(argc, argv, "ros_bridge");
  ros::NodeHandle ros1_node;

  // Initialize ROS 2
  rclcpp::init(argc, argv);
  auto ros2_node = rclcpp::Node::make_shared("ros_bridge");

  std::vector<std::tuple<std::string, std::string, std::string, size_t>>
      topics = {
          {"/ft_sensor/netft_data", "geometry_msgs/WrenchStamped",
            "geometry_msgs/msg/WrenchStamped", 10}};

          // {"iiwa/joint_states", "sensor_msgs/JointState",
          //  "sensor_msgs/msg/JointState", 10},
          // {"iiwa7/joint_states", "sensor_msgs/JointState",
          //  "sensor_msgs/msg/JointState", 10},
          // {"iiwa14/joint_states", "sensor_msgs/JointState",
          //  "sensor_msgs/msg/JointState", 10},
          // {"/mesh_target", "visualization_msgs/Marker",
          //  "visualization_msgs/msg/Marker", 10},
          // {"/passive_control/pos_quat", "geometry_msgs/Pose",
          //  "geometry_msgs/msg/PoseStamped", 10},
          // {"/passive_control/iiwa7/des_pos_quat", "geometry_msgs/PoseStamped",
          //  "geometry_msgs/msg/PoseStamped", 10},
          // {"/passive_control/iiwa14/des_pos_quat", "geometry_msgs/PoseStamped",
          //  "geometry_msgs/msg/PoseStamped", 10},
          // {"/passive_control/iiwa7/des_twist", "geometry_msgs/TwistStamped",
          //  "geometry_msgs/msg/TwistStamped", 10},
          // {"/passive_control/iiwa14/des_twist", "geometry_msgs/TwistStamped",
          //  "geometry_msgs/msg/TwistStamped", 10}};

  // Container for bridge handles
  std::vector<ros1_bridge::BridgeHandles> handles_list;

  // Create bidirectional bridges
  for (const auto &topic : topics) {
    try {
      RCLCPP_INFO(ros2_node->get_logger(), "Creating bridge for topic: %s",
                  std::get<0>(topic).c_str());
      auto handles = ros1_bridge::create_bidirectional_bridge(
          ros1_node, ros2_node,
          std::get<1>(topic), // ROS 1 type
          std::get<2>(topic), // ROS 2 type
          std::get<0>(topic), // Topic name
          std::get<3>(topic)  // Queue size
      );
      handles_list.push_back(handles);
      RCLCPP_INFO(ros2_node->get_logger(), "Successfully bridged topic: %s",
                  std::get<0>(topic).c_str());
    } catch (const std::exception &e) {
      RCLCPP_ERROR(ros2_node->get_logger(), "Failed to bridge topic %s: %s",
                   std::get<0>(topic).c_str(), e.what());
    }
  }

  // Get thread count for ROS 1 spinner from parameter server or use default
  int thread_count = 15;
  if (ros1_node.getParam("thread_count", thread_count)) {
    ROS_INFO("Using %d threads for ROS 1 spinner", thread_count);
  } else {
    ROS_WARN("Parameter 'thread_count' not set, using default value: 15");
  }

  // ROS 1 asynchronous spinner
  ros::AsyncSpinner async_spinner(thread_count);
  async_spinner.start();

  // ROS 2 executor (using MultiThreadedExecutor for better performance)
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(ros2_node);

  // Main loop
  while (ros1_node.ok() && rclcpp::ok()) {
    executor.spin_some(std::chrono::milliseconds(10));
  }

  // Cleanup and shutdown
  RCLCPP_INFO(ros2_node->get_logger(), "Shutting down bridge...");
  rclcpp::shutdown();
  ros::shutdown();

  return 0;
}
