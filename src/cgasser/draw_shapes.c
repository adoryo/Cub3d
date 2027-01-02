/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   draw_shapes.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cgasser <cgasser@student.42lausanne.ch>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 09:39:35 by cgasser           #+#    #+#             */
/*   Updated: 2026/11/02 12:13:31 by cgasser          ###   ####lausanne.ch   */
/*                                                                            */
/* ************************************************************************** */

#include "cgasser.h"

int	ft_draw_wall(t_display *display, int i, int j)
{
	int	x;
	int	y;
	int	k;

	x = j * display->scale;
	y = i * display->scale;
	k = 0;
	while (k < display->scale)
	{
		if (ft_pixel_put(&display->frame, x + k, y, WHITE))
			return (1);
		if (ft_pixel_put(&display->frame, x + k,
				y + display->scale - 1, WHITE))
			return (1);
		if (ft_pixel_put(&display->frame, x, y + k, WHITE))
			return (1);
		if (ft_pixel_put(&display->frame,
				x + display->scale - 1, y + k, WHITE))
			return (1);
		k++;
	}
	return (0);
}

int	ft_draw_circle(t_display *display, int cx, int cy, int radius)
{
	int	x;
	int	y;

	y = cy - radius;
	while (y <= cy + radius)
	{
		x = cx - radius;
		while (x <= cx + radius)
		{
			if ((x - cx) * (x - cx)
				+ (y - cy) * (y - cy) <= radius * radius)
			{
				if (ft_pixel_put(&display->frame, x, y, YELLOW))
					return (1);
			}
			x++;
		}
		y++;
	}
	return (0);
}

int	ft_draw_line(t_img *img, int x[2], int y[2], unsigned int color)
{
	double	p[2];
	double	x_inc;
	double	y_inc;
	int		steps;
	int		i;

	steps = ft_max_int(ft_abs_int(x[1] - x[0]), ft_abs_int(y[1] - y[0]));
	if (steps == 0)
		return (0);
	x_inc = (double)(x[1] - x[0]) / steps;
	y_inc = (double)(y[1] - y[0]) / steps;
	p[0] = x[0];
	p[1] = y[0];
	i = 0;
	while (i <= steps)
	{
		ft_pixel_put(img, (int)p[0], (int)p[1], color);
		p[0] += x_inc;
		p[1] += y_inc;
		i++;
	}
	return (0);
}

int	ft_pixel_put(t_img *img, int x, int y, unsigned int color)
{
	if (x < 0 || x >= WIN_WIDTH || y < 0 || y >= WIN_HEIGHT)
		return (1);
	*(unsigned int *)(img->addr + x * (img->bpp / 8) + y * img->sl) = color;
	return (0);
}
